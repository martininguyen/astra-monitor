# Astra Monitoring - Hackathon MVP Quick Start

This is a simplified, stripped-down version of your replay system built specifically for the hackathon. It demonstrates real-time GStreamer pipeline monitoring with a WebSocket-based dashboard.

## What You've Got

### Backend (C++)
- **[monitoring_main.cpp](monitoring_main.cpp)** - The complete monitoring application
  - Simple GStreamer test pipeline (`videotestsrc ! x264enc ! fakesink`)
  - Native WebSocket server (reused from your existing code)
  - 3 threads: WebSocket server, Heartbeat (1s interval), GStreamer pipeline
  - Automatic error/warning broadcasting

### Frontend (Svelte)
- **[ui/src/lib/components/MonitoringDashboard.svelte](ui/src/lib/components/MonitoringDashboard.svelte)** - The dashboard UI
- **[ui/src/lib/services/AstraNodeService.ts](ui/src/lib/services/AstraNodeService.ts)** - WebSocket client service
- **[ui/src/lib/stores/monitoring.ts](ui/src/lib/stores/monitoring.ts)** - Reactive state stores

## Protocol (As Per Monitoring.md)

### Server → Client Messages

1. **`node_status`** (Heartbeat - every 1 second)
```json
{
  "type": "node_status",
  "payload": {
    "status": "ONLINE",
    "pipelineState": "PLAYING",
    "uptimeSeconds": 1245,
    "bitrateKbps": 4512
  }
}
```

2. **`node_log`** (Real-time alerts)
```json
{
  "type": "node_log",
  "payload": {
    "level": "ERROR",
    "timestamp": "2025-10-30T17:00:00Z",
    "message": "GStreamer error: ..."
  }
}
```

3. **`client_update`** (Connection tracking)
```json
{
  "type": "client_update",
  "payload": {
    "connectedClients": 3
  }
}
```

### Client → Server Messages

1. **`trigger_error`** (Demo trigger)
```json
{
  "type": "trigger_error",
  "payload": {
    "message": "User-simulated error from dashboard"
  }
}
```

## Build & Run

### Prerequisites
- **Windows** with Visual Studio 2022
- **GStreamer** (runtime + development files) installed and in PATH
- **Node.js** (for UI development)

### Backend Build

**Option 1: Quick build script**
```bash
build_monitoring.bat
```

**Option 2: Manual build**
```bash
# Create build directory
mkdir build-monitoring
cd build-monitoring

# Configure
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . --config Release

# Run
cd bin\Release
astra_monitoring.exe
```

### Frontend Setup

```bash
cd ui

# Install dependencies (first time only)
npm install

# Run development server
npm run dev
```

Open browser to `http://localhost:5173` (or whatever Vite shows)

### Alternative: Mock Server (No C++ Build Required!)

**Perfect for quick testing or if you're having build issues!**

The mock server provides identical WebSocket messages for UI testing:

```bash
# Terminal 1: Run mock server
npm install ws  # first time only
node mock-server.js

# Terminal 2: Run UI
cd ui
npm install  # first time only
npm run dev
```

The mock server:
- ✅ Sends heartbeat messages every 1 second
- ✅ Simulates random bitrate fluctuations
- ✅ Responds to error triggers
- ✅ Tracks connected clients
- ✅ Randomly generates warnings

**Use this for your demo if the C++ build is taking too long!**

## What You Can Reuse from the Original App

✅ **100% Reused (Zero Changes):**
- [src/api/websocket_native.cpp](src/api/websocket_native.cpp) & [.h](src/api/websocket_native.h) - Native WebSocket server
- [ui/src/lib/api.ts](ui/src/lib/api.ts) WebSocketClient class pattern (adapted for new messages)
- CMake build system structure
- Threading patterns

✅ **Adapted (Simplified):**
- StatusBroadcaster concept → Simple JSON message helpers
- Multi-threaded architecture → 3 simple threads
- Svelte UI stores → New monitoring stores

❌ **Removed (Too Complex for MVP):**
- Blackmagic SDK integration
- Record/Replay pipelines
- Ring buffer file management
- Multi-angle switching
- Complex control layer state machine

## Demo Flow

1. **Start Backend**
   ```
   cd build-monitoring\bin\Release
   astra_monitoring.exe
   ```
   You'll see: `Connect your dashboard to: ws://localhost:9000`

2. **Start Frontend**
   ```
   cd ui
   npm run dev
   ```
   Dashboard auto-connects to the backend

3. **Watch the Dashboard**
   - ✅ **Node Status** updates every second (green ONLINE indicator)
   - ✅ **Uptime** counter incrementing
   - ✅ **Bitrate** fluctuating (fake random data for demo)
   - ✅ **Live Monitors** count (should show "1 connected")

4. **Trigger Demo Error**
   - Click **"Simulate Error"** button
   - Watch the **Event Log** populate with ERROR message
   - Node status briefly shows ERROR state

## Architecture Diagram

```
┌─────────────────────────────────────────────────┐
│              monitoring_main.cpp                │
├─────────────────────────────────────────────────┤
│                                                 │
│  Thread 1: WebSocket Server (Main)             │
│  ├─ Listen on port 9000                        │
│  ├─ Handle client connections                  │
│  └─ Broadcast JSON to all clients              │
│                                                 │
│  Thread 2: Heartbeat (1 second interval)       │
│  ├─ Calculate uptime                           │
│  ├─ Get pipeline state                         │
│  ├─ Generate fake bitrate                      │
│  └─ Broadcast node_status JSON                 │
│                                                 │
│  Thread 3: GStreamer Pipeline                  │
│  ├─ videotestsrc → x264enc → fakesink         │
│  ├─ Bus watch for errors/warnings              │
│  └─ Auto-broadcast node_log on events          │
│                                                 │
└─────────────────────────────────────────────────┘
                       │
                       │ WebSocket (JSON)
                       ▼
┌─────────────────────────────────────────────────┐
│         Svelte UI (MonitoringDashboard)        │
├─────────────────────────────────────────────────┤
│  Service: AstraNodeService.ts                  │
│  ├─ WebSocket client with auto-reconnect       │
│  └─ Message routing by type                    │
│                                                 │
│  Stores: monitoring.ts                         │
│  ├─ nodeStatus (reactive)                      │
│  ├─ nodeLogs (array, max 100)                  │
│  └─ clientCount (reactive)                     │
│                                                 │
│  Component: MonitoringDashboard.svelte         │
│  ├─ Status card (live updates)                 │
│  ├─ Client count card                          │
│  ├─ Demo controls (simulate error)             │
│  └─ Event log feed (scrollable)                │
└─────────────────────────────────────────────────┘
```

## Hackathon Shortcuts Taken

As per Monitoring.md requirements:

1. **Bitrate is fake**: Random number 3500-5000 Kbps (query ing real GStreamer stats is complex)
2. **Simple pipeline**: videotestsrc instead of real capture card
3. **No persistence**: Logs only in memory, not saved
4. **No authentication**: Open WebSocket (fine for demo)
5. **Single node**: Designed for one GStreamer instance

## Next Steps (Post-Hackathon)

If you want to productionize this:

1. ✅ Replace `videotestsrc` with real Blackmagic capture
2. ✅ Query actual bitrate from GStreamer (`GST_QUERY_BITRATE`)
3. ✅ Add authentication to WebSocket
4. ✅ Persist logs to file/database
5. ✅ Support multiple nodes (one dashboard monitoring many encoders)
6. ✅ Add alerting/notifications
7. ✅ Grafana/Prometheus integration

## Troubleshooting

**Backend won't build:**
- Check GStreamer is in PATH: `gst-launch-1.0 --version`
- Verify Visual Studio 2022 is installed
- Make sure `HAVE_NATIVE_WEBSOCKETS` is defined

**Frontend won't connect:**
- Backend must be running first
- Check console for WebSocket errors
- Verify backend shows: `[WEBSOCKET] Server started on port 9000`

**No heartbeat updates:**
- Check browser console for JavaScript errors
- Verify WebSocket connection is "Connected" (green indicator)
- Backend should log: `Client X connected`

## File Checklist

Backend:
- ✅ `monitoring_main.cpp` - Main application
- ✅ `CMakeLists_monitoring.txt` - Build configuration
- ✅ `build_monitoring.bat` - Quick build script

Frontend:
- ✅ `ui/src/App.svelte` - Entry point (updated)
- ✅ `ui/src/lib/components/MonitoringDashboard.svelte` - Dashboard UI
- ✅ `ui/src/lib/services/AstraNodeService.ts` - WebSocket client
- ✅ `ui/src/lib/stores/monitoring.ts` - State management

Good luck with the hackathon! 🚀
