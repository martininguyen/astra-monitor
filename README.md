# Astra Node Monitor

**Real-time GStreamer Pipeline Health Monitoring with Application-Level Intelligence**

[![NodeOps Template](https://img.shields.io/badge/NodeOps-Template-blue)](https://cloud.nodeops.network/marketplace)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Docker](https://img.shields.io/badge/docker-ready-blue)](https://hub.docker.com)

## Overview

Astra Node Monitor is an intelligent application health monitoring system designed to detect failures that standard process monitors miss. Built for GStreamer-based streaming applications, it provides real-time insights into pipeline health, buffer status, and encoder performance through an intuitive web dashboard.

### The Problem: Silent Failures

Traditional infrastructure monitoring tools (like those provided by NodeOps) monitor **process health**:
- CPU usage
- RAM consumption
- Process status (running/stopped)
- Network connectivity

But these tools **cannot see** application-level failures:
- ❌ Encoder stalls (process running, but not encoding)
- ❌ Pipeline deadlocks (CPU active, but no output)
- ❌ Buffer overflows (memory normal, but data backing up)
- ❌ Bitrate drops (network OK, but stream degraded)

**Astra Node Monitor solves this.** It monitors the GStreamer pipeline *from the inside*, tracking metrics that matter for video applications.

---

## Key Features

### 🔍 Application-Level Intelligence
- **Real-time Pipeline Monitoring**: Track GStreamer pipeline state changes instantly
- **Buffer Health Analysis**: Monitor queue fill levels to predict failures before they happen
- **Bitrate Tracking**: Detect encoder stalls and throughput issues immediately
- **Error Detection**: Catch application-level failures invisible to system monitors

###📊 Interactive Dashboard
- **Live Metrics Display**: Node status, bitrate, buffer health, uptime, and data throughput
- **Trend Visualization**: 60-second bitrate history with SVG-based graphing
- **Diagnostic Event Log**: Real-time error/warning/info feed with timestamps
  - GStreamer pipeline errors (codec failures, resource exhaustion)
  - Encoder state changes (stall detection, recovery events)
  - Buffer warnings (queue overflow predictions)
  - Severity-based color coding for instant triage (red/orange/green)
- **Production Settings**: Configurable bitrate thresholds and buffer warning levels

### 🚀 Production Ready
- **WebSocket API**: Real-time bidirectional communication on port 9000
- **Lightweight**: Minimal overhead on streaming performance
- **Cross-Platform**: Runs on Windows (native) and Linux (Docker)
- **Auto-Reconnect**: Resilient WebSocket connections with exponential backoff

### 🎯 Leading Indicators
Unlike traditional monitoring that tells you *something broke*, Astra provides **leading indicators**:
- Buffer percentage rising → **Encoder may stall soon**
- Bitrate dropping → **Stream quality degrading**
- Pipeline state changes → **Failure in progress**

---

## Use Cases

### 1. **Live Streaming Operations**
Monitor production video streams to detect encoder failures, buffer overruns, and bitrate degradation before viewers notice.

**Example**: A broadcasting company uses Astra to monitor 24/7 news streams. When an encoder starts to stall (buffer fills to 80%), Astra alerts operators *before* the stream goes black.

---

### 2. **Video Encoding Services**
Track encoding pipelines for batch processing jobs, detecting stuck jobs or resource exhaustion.

**Example**: A video transcoding service processes thousands of videos daily. Astra identifies when a job is stuck (0 Kbps bitrate for 30+ seconds) and automatically triggers failover.

---

### 3. **Surveillance Systems**
Monitor camera feeds and recording pipelines, ensuring continuous operation and detecting storage or network issues.

**Example**: A security company runs 500 cameras. Astra detects when a camera feed drops or recording fails, generating alerts via the WebSocket API.

---

### 4. **Content Delivery Networks (CDNs)**
Monitor origin servers and encoding nodes to ensure consistent stream quality across global networks.

**Example**: A CDN monitors ingest nodes with Astra, tracking buffer health to predict when a node needs scaling before congestion occurs.

---

### 5. **Education & Webinar Platforms**
Ensure reliable live event streaming with real-time health monitoring and automatic failure detection.

**Example**: An online learning platform monitors lecture streams. If the encoder stalls mid-session, Astra's instant detection allows automated stream switching.

---

## How It Works

### Architecture

```
┌─────────────────────────────────────────────────────────┐
│                  Astra Node Monitor                     │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  ┌──────────────┐        ┌──────────────┐             │
│  │  GStreamer   │        │  WebSocket   │             │
│  │   Pipeline   │───────▶│    Server    │◀────────┐   │
│  │              │        │  (Port 9000) │         │   │
│  └──────────────┘        └──────────────┘         │   │
│         │                       │                  │   │
│         ├─ Pipeline State       │                  │   │
│         ├─ Buffer Health        │                  │   │
│         ├─ Bitrate Tracking     │                  │   │
│         └─ Error Events         │                  │   │
│                                 │                  │   │
│                                 ▼                  │   │
│                        ┌─────────────────┐        │   │
│                        │ Svelte Dashboard│        │   │
│                        │  (Port 4173)    │        │   │
│                        └─────────────────┘        │   │
│                                 │                  │   │
│                                 └──────────────────┘   │
│                           WebSocket Client             │
└─────────────────────────────────────────────────────────┘
```

### Monitoring Pipeline

1. **Video Source** → Screen capture (demo) or external input
2. **Encoder** → H.264 encoding with quality settings
3. **Queue** → **MONITORED**: Tracks buffer fill percentage
4. **Fakesink** → **MONITORED**: Tracks bitrate and throughput
5. **Metrics Collection** → Aggregates data every second
6. **WebSocket Broadcast** → Sends to connected dashboards

---

## Quick Start

Astra Node Monitor runs as a Docker container that includes everything needed for a complete demo: a C++ monitoring backend, a web dashboard, and a simulated video pipeline. No external dependencies or configuration required.

### What You'll Get

When you run the Astra container, three services start automatically:

1. **GStreamer Pipeline** (simulated video stream)
   - Generates a test pattern (SMPTE color bars)
   - Encodes at 4000 Kbps using H.264
   - Runs on a virtual X11 display inside the container

2. **WebSocket Backend** (port 9000)
   - Monitors the GStreamer pipeline health
   - Tracks bitrate, buffer levels, and errors
   - Broadcasts metrics every second

3. **Web Dashboard** (port 4173)
   - Real-time monitoring interface
   - Interactive demo controls
   - Diagnostic event log

### Prerequisites

- **Docker Desktop** installed and running
- **Ports available**: 9000 (WebSocket), 4173 (dashboard)

---

### Step 1: Build the Docker Image

Navigate to the `astra-monitor` folder and build the image. This creates a self-contained environment with Ubuntu 22.04, GStreamer, Node.js 20, and all dependencies.

```bash
cd astra-monitor
docker build -t astra-monitor .
```

**Build time:** ~3-5 minutes (downloads base image, installs dependencies, compiles C++ code, builds UI)

---

### Step 2: Run the Container

Start the container in detached mode (`-d`) with ports exposed for the WebSocket server and web dashboard.

```bash
docker run -d \
  -p 9000:9000 \
  -p 4173:4173 \
  --name astra-monitor \
  astra-monitor
```

**What happens:**
- Virtual X11 display starts (for screen capture simulation)
- Test pattern video begins playing
- C++ backend launches and connects to the pipeline
- WebSocket server starts listening on port 9000
- Web dashboard starts on port 4173
- Heartbeat broadcasts begin (1 metric/second)

---

### Step 3: Access the Dashboard

Open your browser and navigate to the dashboard:

```bash
# macOS/Linux
open http://localhost:4173

# Windows
start http://localhost:4173

# Or manually open in any browser:
# http://localhost:4173
```

**Expected result:**
- Dashboard loads and connects to WebSocket backend
- **Status**: ONLINE (green badge)
- **Bitrate**: ~4000 Kbps
- **Buffer**: 0% (healthy)
- **Pipeline State**: PLAYING
- **Event log** shows "Pipeline started successfully"

---

### Step 4: Verify Operation

Watch the logs to confirm everything is running:

```bash
docker logs -f astra-monitor
```

**Healthy output looks like:**
```
[WEBSOCKET] Server started on port 9000
[GSTREAMER] Pipeline started successfully
[HEARTBEAT] Thread started
[BUFFER] current=0 bytes, max=10485760 bytes, percent=0%
Web Dashboard: http://localhost:4173
```

Press `Ctrl+C` to stop watching logs (container keeps running).

---

### Step 5: Test the Demo (Optional)

Try the "Silent Failure" simulation to see Astra detect what standard monitors miss:

1. In the dashboard, find the **Demo Controls** panel
2. Click **"Simulate Error"**
3. Watch what happens:
   - **Bitrate** drops to 0 Kbps (encoder stalled)
   - **Buffer** fills to 80-100% (data backing up)
   - **Status** changes to ERROR (red badge)
   - **Event log** shows "FATAL: Encoder stalled"
4. Click **"Reset Error"** to recover
   - Bitrate returns to ~4000 Kbps
   - Buffer drains to 0%
   - Status returns to ONLINE

**The point:** A standard process monitor would still show "HEALTHY" because the process is running. Astra detects the application-level failure instantly.

---

### Step 6: Stop the Container

When you're done testing:

```bash
docker stop astra-monitor
docker rm astra-monitor
```

---

### Troubleshooting

**Problem:** Dashboard won't connect to WebSocket

```bash
# Check if backend is running
docker logs astra-monitor | grep "WEBSOCKET"
# Should show: [WEBSOCKET] Server started on port 9000

# Check if ports are accessible
curl http://localhost:4173
# Should return HTML

# Restart the container
docker restart astra-monitor
```

**Problem:** "Port already in use" error

```bash
# Find what's using the ports
# Windows:
netstat -ano | findstr ":9000"
netstat -ano | findstr ":4173"

# macOS/Linux:
lsof -i :9000
lsof -i :4173

# Stop any conflicting services or use different ports:
docker run -d -p 9001:9000 -p 4174:4173 --name astra-monitor astra-monitor
# Then access: http://localhost:4174
```

**Problem:** Docker build fails

```bash
# Clear Docker cache and rebuild
docker system prune -a
cd astra-monitor
docker build --no-cache -t astra-monitor .
```

---

### Building from Source (Windows)

For development or integration into existing applications:

**Prerequisites:**
- Visual Studio 2022 (C++17 support)
- GStreamer 1.20+ (installed to `C:\Program Files\gstreamer\1.0\msvc_x86_64`)
- Node.js 18+
- CMake 3.15+

**Build steps:**

```bash
# Clone the repository
git clone https://github.com/YOUR_USERNAME/astra-monitor.git
cd astra-monitor

# Build the C++ backend
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release --target astra_monitoring

# Build the UI
cd ../ui
npm install
npm run build

# Run the monitoring application
cd ../build/bin
./astra_monitoring.exe
```

**Then open:** http://localhost:4173

---

### Deploying to NodeOps Cloud

Deploy Astra Node Monitor to NodeOps infrastructure in minutes:

**Prerequisites:**
- NodeOps account ([sign up](https://cloud.nodeops.network))
- Docker image pushed to Docker Hub (or use the provided Dockerfile)

**Step 1: Prepare your Docker image**

```bash
# Tag the image for Docker Hub
docker tag astra-monitor:latest YOUR_DOCKERHUB_USERNAME/astra-monitor:latest

# Login to Docker Hub
docker login

# Push the image
docker push YOUR_DOCKERHUB_USERNAME/astra-monitor:latest
```

**Step 2: Update the NodeOps configuration**

Edit `nodeops.yaml` and replace placeholders:
- `YOUR_DOCKERHUB_USERNAME` → Your Docker Hub username
- `your-email@domain.com` → Your support email
- Update screenshot URLs (optional)

**Step 3: Deploy to NodeOps**

```bash
# Install NodeOps CLI (if not already installed)
npm install -g @nodeops/cli

# Login to NodeOps
nodeops login

# Deploy the application
nodeops deploy -f nodeops.yaml

# Check deployment status
nodeops status astra-node-monitor

# View logs
nodeops logs astra-node-monitor
```

**Step 4: Access your deployment**

After deployment completes, NodeOps will provide:
- **Dashboard URL**: `http://{NODE_IP}:4173`
- **WebSocket API**: `ws://{NODE_IP}:9000`

**Configuration Options:**

The deployment supports these customizable parameters:
- `BITRATE_THRESHOLD` - Alert threshold in Kbps (default: 3000)
- `BUFFER_WARNING_LEVEL` - Buffer warning percentage (default: 70)

**Resource Allocation:**

Default resources (adjustable in `nodeops.yaml`):
- **CPU**: 0.5 cores (request), 2 cores (limit)
- **Memory**: 1 GB (request), 4 GB (limit)

**Monitoring:**

NodeOps automatically monitors:
- Container health (HTTP health checks on port 4173)
- Resource usage (CPU, memory)
- WebSocket connection count
- Pipeline status metrics

---

## Demo: Proving the Value

Astra includes a built-in **error simulation demo** that proves why application-level monitoring is essential.

### Scenario: The "Silent Failure"

1. **Open Dashboard**: `http://localhost:4173`
2. **Observe Normal Operation**:
   - Status: **ONLINE** (green)
   - Bitrate: ~4000 Kbps
   - Buffer: 0% (healthy)

3. **Click "Simulate Error"**:
   - **What happens in the application**:
     - Process is still running (CPU: 20%, RAM: 2GB)
     - GStreamer pipeline state: PLAYING
     - **But encoder has stalled** (blocking probe installed)

   - **What a standard monitor sees**:
     - Process: ✅ RUNNING
     - CPU: ✅ 20% (normal)
     - RAM: ✅ 2GB (normal)
     - **Status**: **HEALTHY** ← **WRONG!**

   - **What Astra sees**:
     - Bitrate: ❌ **0 Kbps** (dropped instantly)
     - Buffer: ❌ **80-100%** (critical, red bar)
     - Status: ❌ **ERROR** (red badge)
     - Log: "FATAL: Encoder stalled"

4. **Click "Reset Error"**:
   - Astra removes the blocking probe
   - Bitrate recovers to ~4000 Kbps
   - Buffer drains to 0%
   - Status returns to **ONLINE**

### The Proof

This demo shows that:
- **Standard monitors are blind** to application-level failures
- **Buffer Health is a leading indicator** (fills *before* complete failure)
- **Astra detects failures instantly** (within 1 second)

---

## Diagnostic Capabilities

### Real-Time Event Log

Astra provides a detailed event log that shows **exactly what's happening** inside your pipeline, not just that something is wrong. This is critical for diagnosis and troubleshooting.

**Example Log Messages:**

```
[INFO]    14:32:15  Pipeline started successfully
[INFO]    14:32:16  Fakesink handoff signal connected for bitrate tracking
[INFO]    14:32:16  Queue element found for buffer health monitoring
[WARNING] 14:35:42  Buffer level at 75% - encoder may stall soon
[ERROR]   14:36:12  GStreamer error: Could not encode stream
[ERROR]   14:36:12  FATAL: Encoder stalled
[INFO]    14:36:45  Pipeline recovered - bitrate restored
```

**What Makes This Valuable:**

| Standard Infrastructure Monitor | Astra Application Monitor |
|----------------------------------|---------------------------|
| ❌ "Service is down" | ✅ "GStreamer error: x264 encoder init failed" |
| ❌ "High CPU usage" | ✅ "Buffer at 85% - queue overflow imminent" |
| ❌ "Process restarted" | ✅ "Pipeline state changed: PLAYING → ERROR" |
| ❌ Generic health check | ✅ "Bitrate dropped to 0 Kbps - encoder stalled" |

**Log Levels:**
- **🔴 ERROR**: Critical failures (encoder crashes, pipeline errors, fatal stalls)
- **🟠 WARNING**: Degradation signals (buffer warnings, bitrate fluctuations)
- **🟢 INFO**: Normal operations (startup, recovery, state changes)

The color-coded log feed allows operators to instantly identify and triage issues in real-time.

---

## API Reference

### WebSocket Protocol (Port 9000)

#### Server → Client Messages

**Node Status** (sent every 1 second):
```json
{
  "type": "node_status",
  "payload": {
    "status": "ONLINE",           // ONLINE | OFFLINE | ERROR
    "pipelineState": "PLAYING",   // NULL | READY | PAUSED | PLAYING | ERROR
    "uptimeSeconds": 3600,
    "bitrateKbps": 4127,
    "bufferPercent": 5,           // 0-100 (leading indicator)
    "totalBytes": 18874368000     // Total data processed (bytes)
  }
}
```

**Node Log** (sent on events):
```json
{
  "type": "node_log",
  "payload": {
    "level": "ERROR",             // INFO | WARNING | ERROR
    "timestamp": "2025-10-31T20:15:00Z",
    "message": "Encoder stalled - buffer critical"
  }
}
```

**Client Update** (sent on connection changes):
```json
{
  "type": "client_update",
  "payload": {
    "connectedClients": 3
  }
}
```

#### Client → Server Commands

**Trigger Error** (for demo):
```json
{
  "type": "trigger_error",
  "payload": {
    "message": "User-triggered test"
  }
}
```

**Reset Error**:
```json
{
  "type": "reset_error",
  "payload": {}
}
```

---

## Technical Stack

- **Backend**: C++17, GStreamer 1.24+, libwebsockets 4.3+
- **Frontend**: Svelte 5, TypeScript, Vite
- **Build System**: CMake 3.20+
- **Containerization**: Docker, Ubuntu 22.04 base

---

## Benefits for NodeOps Users

1. **Complements Infrastructure Monitoring**: NodeOps monitors the server, Astra monitors the application
2. **Early Warning System**: Detect failures before they impact users
3. **Reduced Downtime**: Faster detection = faster recovery
4. **Operational Insights**: Understand *why* applications fail, not just *that* they failed

---

## License

MIT License - see [LICENSE](LICENSE) file for details.

---

## Contributing

Contributions welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

---

## Support

- **Documentation**: [Full docs](https://github.com/YOUR_USERNAME/astra-monitor/wiki)
- **Issues**: [GitHub Issues](https://github.com/YOUR_USERNAME/astra-monitor/issues)
- **Demo Video**: [Watch on YouTube](YOUR_YOUTUBE_LINK)

---

## Acknowledgments

Built for the NodeOps Build-a-thon 2025. Special thanks to the GStreamer community and the NodeOps team for providing infrastructure that makes reliable video streaming possible.
