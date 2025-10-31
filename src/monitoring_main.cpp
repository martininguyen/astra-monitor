/**
 * Simplified Monitoring Application
 *
 * Demonstrates GStreamer pipeline health monitoring with WebSocket broadcasting.
 * This is a stripped-down version for hackathon MVP - reuses existing WebSocket
 * and status broadcasting infrastructure.
 */

#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <mutex>

#ifdef HAVE_NATIVE_WEBSOCKETS
#include "src/api/websocket_native.h"
#endif

#include <gst/gst.h>

// Global state
std::atomic<bool> g_running{true};
std::atomic<int> g_connected_clients{0};
GstElement* g_pipeline = nullptr;

#ifdef HAVE_NATIVE_WEBSOCKETS
api::NativeWebSocketServer* g_ws_server = nullptr;
#endif

// Bitrate tracking (MVP Metric: Video Bitrate)
std::atomic<uint64_t> g_total_bytes{0};
std::atomic<int> g_current_bitrate_kbps{0};
std::mutex g_bitrate_mutex;
auto g_bitrate_start = std::chrono::steady_clock::now();

// NEW METRICS: Buffer Health & Total Data Sent
GstElement* g_queue_element = nullptr;
guint g_queue_max_bytes = 0;
std::atomic<uint64_t> g_total_bytes_sent{0};

// Error simulation (Silent Failure Demo)
std::atomic<bool> g_simulate_error{false};
gulong g_probe_id = 0;  // Pad probe ID for blocking the queue

// Get current ISO timestamp
std::string get_iso_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

// Create JSON message for node_status (Use Case 1: Heartbeat)
std::string create_node_status_json(const std::string& status,
                                    const std::string& pipeline_state,
                                    int uptime_seconds,
                                    int bitrate_kbps,
                                    int buffer_percent,
                                    uint64_t total_bytes) {
    std::stringstream json;
    json << "{"
         << "\"type\":\"node_status\","
         << "\"payload\":{"
         << "\"status\":\"" << status << "\","
         << "\"pipelineState\":\"" << pipeline_state << "\","
         << "\"uptimeSeconds\":" << uptime_seconds << ","
         << "\"bitrateKbps\":" << bitrate_kbps << ","
         << "\"bufferPercent\":" << buffer_percent << ","
         << "\"totalBytes\":" << total_bytes
         << "}}";
    return json.str();
}

// Create JSON message for node_log (Use Case 2: Alerts)
std::string create_node_log_json(const std::string& level,
                                 const std::string& message) {
    std::stringstream json;
    json << "{"
         << "\"type\":\"node_log\","
         << "\"payload\":{"
         << "\"level\":\"" << level << "\","
         << "\"timestamp\":\"" << get_iso_timestamp() << "\","
         << "\"message\":\"" << message << "\""
         << "}}";
    return json.str();
}

// Create JSON message for client_update (Use Case 3: Client Monitoring)
std::string create_client_update_json(int connected_clients) {
    std::stringstream json;
    json << "{"
         << "\"type\":\"client_update\","
         << "\"payload\":{"
         << "\"connectedClients\":" << connected_clients
         << "}}";
    return json.str();
}

// Get GStreamer pipeline state as string
std::string get_pipeline_state_string(GstElement* pipeline) {
    if (!pipeline) return "NULL";

    GstState state, pending;
    GstStateChangeReturn ret = gst_element_get_state(pipeline, &state, &pending, 0);

    if (ret == GST_STATE_CHANGE_FAILURE) return "ERROR";

    switch (state) {
        case GST_STATE_NULL: return "NULL";
        case GST_STATE_READY: return "READY";
        case GST_STATE_PAUSED: return "PAUSED";
        case GST_STATE_PLAYING: return "PLAYING";
        default: return "UNKNOWN";
    }
}

// Fakesink handoff callback - called for every buffer (MVP Metric: Real Bitrate)
void on_fakesink_handoff(GstElement* fakesink, GstBuffer* buffer, GstPad* pad, gpointer user_data) {
    // Silent Failure Simulation: If error flag is set, drop the buffer (don't count bytes)
    // Pipeline stays PLAYING but bitrate drops to 0 - standard monitors won't catch this!
    if (g_simulate_error) {
        return;  // Drop the buffer - bitrate will flatline
    }

    // Count bytes from this buffer
    gsize buffer_size = gst_buffer_get_size(buffer);
    g_total_bytes += buffer_size;
    g_total_bytes_sent += buffer_size;  // NEW METRIC: Track cumulative bytes

    // Calculate bitrate every second
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_bitrate_start).count();

    if (elapsed >= 1000) {  // Every 1 second
        std::lock_guard<std::mutex> lock(g_bitrate_mutex);

        // Bitrate in Kbps = (bytes * 8) / (time_in_seconds * 1000)
        double seconds = elapsed / 1000.0;
        uint64_t bits = g_total_bytes * 8;
        g_current_bitrate_kbps = static_cast<int>(bits / (seconds * 1000));

        // Reset for next measurement window
        g_total_bytes = 0;
        g_bitrate_start = now;
    }
}

// GStreamer bus callback - handles errors and warnings
gboolean bus_callback(GstBus* bus, GstMessage* message, gpointer data) {
    switch (GST_MESSAGE_TYPE(message)) {
        case GST_MESSAGE_ERROR: {
            GError* err;
            gchar* debug;
            gst_message_parse_error(message, &err, &debug);

            std::string error_msg = "GStreamer error: ";
            error_msg += err->message;

            std::cout << "[ERROR] " << error_msg << std::endl;

            // Broadcast the error alert
#ifdef HAVE_NATIVE_WEBSOCKETS
            if (g_ws_server) {
                g_ws_server->broadcastMessage(create_node_log_json("ERROR", error_msg));
                g_ws_server->broadcastMessage(create_node_status_json("ERROR", "ERROR", 0, 0, 0, 0));
            }
#endif

            g_error_free(err);
            g_free(debug);
            break;
        }

        case GST_MESSAGE_WARNING: {
            GError* err;
            gchar* debug;
            gst_message_parse_warning(message, &err, &debug);

            std::string warning_msg = "GStreamer warning: ";
            warning_msg += err->message;

            std::cout << "[WARNING] " << warning_msg << std::endl;

            // Broadcast the warning alert
#ifdef HAVE_NATIVE_WEBSOCKETS
            if (g_ws_server) {
                g_ws_server->broadcastMessage(create_node_log_json("WARNING", warning_msg));
            }
#endif

            g_error_free(err);
            g_free(debug);
            break;
        }

        case GST_MESSAGE_EOS:
            std::cout << "[INFO] End of stream" << std::endl;
            g_running = false;
            break;

        default:
            break;
    }

    return TRUE;
}

// Thread 2: Heartbeat - broadcasts node_status every 1 second
void heartbeat_thread() {
    std::cout << "[HEARTBEAT] Thread started" << std::endl;

    auto start_time = std::chrono::steady_clock::now();

    while (g_running) {
        // Calculate uptime
        auto now = std::chrono::steady_clock::now();
        auto uptime = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();

        // Get pipeline state
        std::string pipeline_state = get_pipeline_state_string(g_pipeline);

        // Get REAL bitrate from fakesink handoff callback (MVP Metric)
        int bitrate = g_current_bitrate_kbps.load();

        // NEW METRIC: Calculate buffer health (queue fill percentage)
        int buffer_percent = 0;
        if (g_queue_element && g_queue_max_bytes > 0) {
            guint current_level = 0;
            g_object_get(g_queue_element, "current-level-bytes", &current_level, NULL);
            buffer_percent = static_cast<int>((100.0 * current_level) / g_queue_max_bytes);
            std::cout << "[BUFFER] current=" << current_level << " bytes, max=" << g_queue_max_bytes
                      << " bytes, percent=" << buffer_percent << "%" << std::endl;
        }

        // NEW METRIC: Get total bytes sent
        uint64_t total_sent = g_total_bytes_sent.load();

        // Determine overall status
        std::string status = (pipeline_state == "PLAYING") ? "ONLINE" : "OFFLINE";

        // Create and broadcast heartbeat with NEW METRICS
        std::string heartbeat = create_node_status_json(status, pipeline_state, uptime, bitrate, buffer_percent, total_sent);

#ifdef HAVE_NATIVE_WEBSOCKETS
        if (g_ws_server) {
            g_ws_server->broadcastMessage(heartbeat);
        }
#endif

        // Sleep for 1 second
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "[HEARTBEAT] Thread stopped" << std::endl;
}

// Thread 3: GStreamer Pipeline
void gstreamer_thread() {
    std::cout << "[GSTREAMER] Thread started" << std::endl;

    // Screen capture pipeline: platform-specific source ! x264enc ! fakesink
    GError* error = nullptr;
#ifdef _WIN32
    // Windows: Use DirectX screen capture
    const char* pipeline_str =
        "dx9screencapsrc ! "
        "videoconvert ! "
        "videoscale ! "
        "video/x-raw,width=1920,height=1080,framerate=30/1 ! "
        "queue name=q ! "  // NEW METRIC: Named queue for buffer health monitoring
        "x264enc bitrate=4000 speed-preset=ultrafast tune=zerolatency ! "
        "fakesink sync=true";
#else
    // Linux: Use X11 screen capture
    const char* pipeline_str =
        "ximagesrc display-name=:99 use-damage=0 ! "
        "videoconvert ! "
        "videoscale ! "
        "video/x-raw,width=1920,height=1080,framerate=30/1 ! "
        "queue name=q ! "  // NEW METRIC: Named queue for buffer health monitoring
        "x264enc bitrate=4000 speed-preset=ultrafast tune=zerolatency ! "
        "fakesink sync=true";
#endif

    g_pipeline = gst_parse_launch(pipeline_str, &error);

    if (!g_pipeline || error) {
        std::string error_msg = error ? error->message : "Failed to create pipeline";
        std::cerr << "[ERROR] Pipeline creation failed: " << error_msg << std::endl;

#ifdef HAVE_NATIVE_WEBSOCKETS
        if (g_ws_server) {
            g_ws_server->broadcastMessage(create_node_log_json("ERROR", error_msg));
        }
#endif

        if (error) g_error_free(error);
        return;
    }

    // Set up bus watch for error monitoring
    GstBus* bus = gst_element_get_bus(g_pipeline);
    gst_bus_add_watch(bus, bus_callback, nullptr);
    gst_object_unref(bus);

    // Connect fakesink handoff signal for REAL bitrate tracking (MVP Metric)
    GstElement* fakesink = gst_bin_get_by_name(GST_BIN(g_pipeline), "fakesink0");
    if (fakesink) {
        g_object_set(G_OBJECT(fakesink), "signal-handoffs", TRUE, NULL);
        g_signal_connect(fakesink, "handoff", G_CALLBACK(on_fakesink_handoff), nullptr);
        gst_object_unref(fakesink);
        std::cout << "[GSTREAMER] Fakesink handoff signal connected for bitrate tracking" << std::endl;
    } else {
        std::cerr << "[WARNING] Could not find fakesink element for bitrate tracking" << std::endl;
    }

    // Get queue element for buffer health monitoring (NEW METRIC)
    g_queue_element = gst_bin_get_by_name(GST_BIN(g_pipeline), "q");
    if (g_queue_element) {
        g_object_get(g_queue_element, "max-size-bytes", &g_queue_max_bytes, NULL);
        std::cout << "[GSTREAMER] Queue element found for buffer health monitoring (max: "
                  << g_queue_max_bytes << " bytes)" << std::endl;
    } else {
        std::cerr << "[WARNING] Could not find queue element for buffer health tracking" << std::endl;
    }

    // Start playing
    GstStateChangeReturn ret = gst_element_set_state(g_pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        std::cerr << "[ERROR] Failed to set pipeline to PLAYING state" << std::endl;

#ifdef HAVE_NATIVE_WEBSOCKETS
        if (g_ws_server) {
            g_ws_server->broadcastMessage(
                create_node_log_json("ERROR", "Failed to start pipeline")
            );
        }
#endif

        gst_object_unref(g_pipeline);
        g_pipeline = nullptr;
        return;
    }

    std::cout << "[GSTREAMER] Pipeline started successfully" << std::endl;

#ifdef HAVE_NATIVE_WEBSOCKETS
    if (g_ws_server) {
        g_ws_server->broadcastMessage(
            create_node_log_json("INFO", "GStreamer pipeline started successfully")
        );
    }
#endif

    // Keep the pipeline running
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Cleanup
    std::cout << "[GSTREAMER] Stopping pipeline..." << std::endl;
    gst_element_set_state(g_pipeline, GST_STATE_NULL);
    gst_object_unref(g_pipeline);
    g_pipeline = nullptr;

    std::cout << "[GSTREAMER] Thread stopped" << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "=== Astra Monitoring System ===" << std::endl;
    std::cout << "Starting up..." << std::endl;

    // Initialize GStreamer
    gst_init(&argc, &argv);

    int port = 9000;

#ifdef HAVE_NATIVE_WEBSOCKETS
    // Initialize WebSocket server
    g_ws_server = new api::NativeWebSocketServer();
    if (!g_ws_server->initialize(port)) {
        std::cerr << "[ERROR] Failed to initialize WebSocket server on port " << port << std::endl;
        delete g_ws_server;
        return 1;
    }

    std::cout << "[WEBSOCKET] Server started on port " << port << std::endl;

    // Set up connection callback to track client count
    g_ws_server->setConnectionCallback([](int client_id, bool connected) {
        if (connected) {
            g_connected_clients++;
            std::cout << "[WEBSOCKET] Client " << client_id << " connected. Total: "
                     << g_connected_clients << std::endl;
        } else {
            g_connected_clients--;
            std::cout << "[WEBSOCKET] Client " << client_id << " disconnected. Total: "
                     << g_connected_clients << std::endl;
        }

        // Broadcast client update
        if (g_ws_server) {
            g_ws_server->broadcastMessage(create_client_update_json(g_connected_clients));
        }
    });

    // Blocking probe callback - blocks data flow to simulate encoder stall
    auto blocking_probe = [](GstPad* pad, GstPadProbeInfo* info, gpointer user_data) -> GstPadProbeReturn {
        // Return GST_PAD_PROBE_OK to block the pad (data stops flowing)
        // This causes the queue to fill up, demonstrating buffer health warning
        return GST_PAD_PROBE_OK;
    };

    // Set up message callback to handle demo trigger
    g_ws_server->setMessageCallback([blocking_probe](int client_id, const std::string& message) {
        std::cout << "[WEBSOCKET] Received from client " << client_id << ": " << message << std::endl;

        // Check if it's a trigger_error command
        if (message.find("\"type\":\"trigger_error\"") != std::string::npos) {
            std::cout << "[DEMO] ===== SILENT FAILURE SIMULATION =====" << std::endl;
            std::cout << "[DEMO] Pipeline stays RUNNING, but encoder has STALLED" << std::endl;
            std::cout << "[DEMO] System monitor would show 'HEALTHY', but Astra catches it!" << std::endl;

            // THE MAGIC: Set the atomic flag to stop counting bytes
            // The handoff callback will now drop all buffers
            g_simulate_error = true;

            // BUFFER HEALTH DEMO: Block the queue's output pad
            // This causes data to back up in the queue, filling the buffer
            if (g_queue_element && g_probe_id == 0) {
                GstPad* src_pad = gst_element_get_static_pad(g_queue_element, "src");
                if (src_pad) {
                    g_probe_id = gst_pad_add_probe(src_pad, GST_PAD_PROBE_TYPE_BLOCK_DOWNSTREAM,
                                                    blocking_probe, nullptr, nullptr);
                    gst_object_unref(src_pad);
                    std::cout << "[DEMO] Queue output BLOCKED - buffer will fill up!" << std::endl;
                }
            }

            if (g_ws_server) {
                // Broadcast the error log
                g_ws_server->broadcastMessage(
                    create_node_log_json("ERROR", "FATAL: x264enc encoder has stalled (Silent Failure Demo)")
                );

                // Broadcast status with ERROR and bitrate=0
                // Pipeline state remains "PLAYING" (system monitor still shows "healthy")
                // But bitrate is 0 (Astra detects the failure)
                g_ws_server->broadcastMessage(
                    create_node_status_json("ERROR", "PLAYING", 0, 0, 0, g_total_bytes_sent.load())
                );
            }
        }
        // Check if it's a reset_error command
        else if (message.find("\"type\":\"reset_error\"") != std::string::npos) {
            std::cout << "[DEMO] ===== RECOVERY SIMULATION =====" << std::endl;
            std::cout << "[DEMO] Encoder has been RESTARTED" << std::endl;
            std::cout << "[DEMO] Bitrate will recover to normal levels" << std::endl;

            // RECOVERY: Clear the atomic flag to resume counting bytes
            g_simulate_error = false;

            // BUFFER HEALTH DEMO: Unblock the queue's output pad
            // This allows the backed-up data to drain and buffer to return to 0%
            if (g_queue_element && g_probe_id != 0) {
                GstPad* src_pad = gst_element_get_static_pad(g_queue_element, "src");
                if (src_pad) {
                    gst_pad_remove_probe(src_pad, g_probe_id);
                    g_probe_id = 0;
                    gst_object_unref(src_pad);
                    std::cout << "[DEMO] Queue output UNBLOCKED - buffer will drain!" << std::endl;
                }
            }

            if (g_ws_server) {
                // Broadcast recovery log
                g_ws_server->broadcastMessage(
                    create_node_log_json("INFO", "Encoder recovered - bitrate resuming to normal levels")
                );
            }
        }
    });

#else
    std::cerr << "[ERROR] Native WebSocket support not compiled in!" << std::endl;
    return 1;
#endif

    // Start the background threads
    std::thread gst_thread(gstreamer_thread);
    std::thread hb_thread(heartbeat_thread);

    std::cout << "\n[READY] All systems operational!" << std::endl;
    std::cout << "Press Ctrl+C to stop..." << std::endl;
    std::cout << "\nConnect your dashboard to: ws://localhost:" << port << std::endl;
    std::cout << "=================================\n" << std::endl;

    // Main thread: Keep running until interrupted
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    // Cleanup
    std::cout << "\nShutting down..." << std::endl;

    gst_thread.join();
    hb_thread.join();

#ifdef HAVE_NATIVE_WEBSOCKETS
    g_ws_server->shutdown();
    delete g_ws_server;
#endif

    gst_deinit();

    std::cout << "Shutdown complete. Goodbye!" << std::endl;
    return 0;
}
