# Astra Monitoring System - Production Deployment Guide

## Overview

This is a **production-ready** GStreamer monitoring application with real-time WebSocket broadcasting and a modern Svelte dashboard.

## System Architecture

```
┌─────────────────────────────────────┐
│   C++ Backend (astra_monitoring)    │
│                                     │
│  • GStreamer Pipeline               │
│    (videotestsrc → x264enc)        │
│  • WebSocket Server (port 9000)     │
│  • Multi-threaded Architecture      │
│    - Main: WebSocket server         │
│    - Thread 1: Heartbeat (1s)       │
│    - Thread 2: GStreamer pipeline   │
│                                     │
└──────────┬──────────────────────────┘
           │ WebSocket (JSON)
           ▼
┌─────────────────────────────────────┐
│     Svelte UI Dashboard             │
│                                     │
│  • Real-time monitoring             │
│  • Auto-reconnecting WebSocket      │
│  • Reactive state management        │
│  • TypeScript + Svelte 5            │
│                                     │
└─────────────────────────────────────┘
```

## Production Requirements

### System Requirements
- **OS**: Windows 10/11 (64-bit)
- **RAM**: 4GB minimum, 8GB recommended
- **Compiler**: Visual Studio 2019/2022 with C++ tools
- **GStreamer**: 1.0+ (MSVC x86_64 build)
- **Node.js**: 18+ (for UI development server)

### Dependencies
- **GStreamer** (C:/Program Files/gstreamer/1.0/msvc_x86_64)
- **WebSocket** (ws2_32, wsock32 - included in Windows SDK)
- **Node.js packages** (see ui/package.json)

## Build Instructions

### Backend (C++)

```cmd
# Using existing build system
cd C:\Users\marti\Documents\Projects\TiniMoments

# Reconfigure if needed
cd build
cmake ..

# Build monitoring app
cmake --build . --target astra_monitoring --config Release

# Executable will be at: build\Release\astra_monitoring.exe
```

### Frontend (Svelte)

```cmd
cd ui

# Install dependencies (first time)
npm install

# For development
npm run dev

# For production build
npm run build
# Output will be in ui/dist/
```

## Running the Production System

### Option 1: Quick Start (Recommended)

```cmd
# Terminal 1: Backend
run_monitoring.bat

# Terminal 2: Frontend
cd ui
npm run dev
```

Then open: **http://localhost:5173**

### Option 2: Manual Start

**Terminal 1 - Backend:**
```cmd
set PATH=%PATH%;C:\Program Files\gstreamer\1.0\msvc_x86_64\bin
cd build\Release
astra_monitoring.exe
```

**Terminal 2 - Frontend:**
```cmd
cd ui
npm run dev
```

## WebSocket Protocol

### Server → Client Messages

#### 1. node_status (Heartbeat - 1s interval)
```json
{
  "type": "node_status",
  "payload": {
    "status": "ONLINE",           // ONLINE | OFFLINE | ERROR
    "pipelineState": "PLAYING",   // NULL | READY | PAUSED | PLAYING | ERROR
    "uptimeSeconds": 1245,
    "bitrateKbps": 4512
  }
}
```

#### 2. node_log (Real-time alerts)
```json
{
  "type": "node_log",
  "payload": {
    "level": "ERROR",             // INFO | WARNING | ERROR
    "timestamp": "2025-10-30T17:00:00Z",
    "message": "GStreamer error: ..."
  }
}
```

#### 3. client_update (Connection tracking)
```json
{
  "type": "client_update",
  "payload": {
    "connectedClients": 3
  }
}
```

### Client → Server Messages

#### trigger_error (Demo/Testing)
```json
{
  "type": "trigger_error",
  "payload": {
    "message": "User-simulated error from dashboard"
  }
}
```

## File Structure

```
TiniMoments/
├── build/
│   └── Release/
│       └── astra_monitoring.exe    ← Production backend
│
├── ui/
│   ├── src/
│   │   ├── lib/
│   │   │   ├── components/
│   │   │   │   └── MonitoringDashboard.svelte
│   │   │   ├── services/
│   │   │   │   └── AstraNodeService.ts
│   │   │   └── stores/
│   │   │       └── monitoring.ts
│   │   └── App.svelte
│   ├── package.json
│   └── dist/                       ← Production UI build
│
├── src/
│   ├── api/
│   │   └── websocket_native.cpp    ← WebSocket server (reused)
│   └── ...
│
├── monitoring_main.cpp             ← Main application entry point
├── run_monitoring.bat              ← Quick launcher
└── CMakeLists.txt                  ← Build configuration
```

## Configuration

### Backend Configuration

Edit `monitoring_main.cpp` to customize:

**WebSocket Port** (line ~164):
```cpp
int port = 9000;  // Change to your desired port
```

**Heartbeat Interval** (line ~153):
```cpp
std::this_thread::sleep_for(std::chrono::seconds(1));  // Change interval
```

**GStreamer Pipeline** (line ~182):
```cpp
g_pipeline = gst_parse_launch(
    "videotestsrc is-live=true ! "
    "video/x-raw,width=1920,height=1080,framerate=30/1 ! "
    "x264enc bitrate=4000 speed-preset=ultrafast tune=zerolatency ! "
    "fakesink sync=true",
    &error
);
// Replace videotestsrc with your actual source
```

### Frontend Configuration

Edit `ui/src/lib/services/AstraNodeService.ts`:

**WebSocket URL** (line ~34):
```typescript
constructor(url: string = 'ws://localhost:9000') {
  this.url = url;
}
```

**Reconnect Settings** (lines ~31-32):
```typescript
private maxReconnectAttempts = 5;  // Max reconnection attempts
```

## Production Deployment Checklist

### Pre-Deployment
- [ ] Built with Release configuration
- [ ] GStreamer DLLs accessible in PATH
- [ ] WebSocket port (9000) not blocked by firewall
- [ ] UI built for production (`npm run build`)
- [ ] Tested on target environment

### Deployment
- [ ] Copy `build/Release/astra_monitoring.exe` to target
- [ ] Ensure GStreamer runtime is installed on target
- [ ] Copy `ui/dist/` to web server OR use `npm run preview`
- [ ] Configure firewall rules for port 9000
- [ ] Set up process monitoring (optional: PM2, systemd, etc.)

### Post-Deployment
- [ ] Verify backend starts and listens on port 9000
- [ ] Verify UI can connect to WebSocket
- [ ] Test heartbeat messages arriving
- [ ] Test error simulation
- [ ] Monitor memory usage over time
- [ ] Check GStreamer pipeline health

## Production Best Practices

### Backend
1. **Error Handling**: The app includes comprehensive GStreamer bus message handling
2. **Threading**: Separate threads for WebSocket, heartbeat, and GStreamer prevent blocking
3. **Resource Management**: Proper cleanup in destructors and shutdown handlers
4. **Logging**: All events are broadcast to connected clients

### Frontend
5. **Auto-Reconnect**: WebSocket service automatically reconnects on disconnect
6. **Error Boundaries**: UI gracefully handles missing data
7. **State Management**: Centralized Svelte stores for predictable state
8. **Performance**: Virtual scrolling for log feed (limits to 100 entries)

### Security Considerations
⚠️ **Current Implementation**: No authentication/authorization

For production, consider adding:
- WebSocket authentication (API keys, JWT tokens)
- TLS/SSL for encrypted communication
- Rate limiting on WebSocket messages
- Input validation on client messages
- CORS configuration
- Helmet.js for HTTP headers (if serving UI over HTTP)

## Monitoring & Maintenance

### Health Checks

**Backend Health**:
```bash
# Check if process is running
tasklist /FI "IMAGENAME eq astra_monitoring.exe"

# Check port is listening
netstat -an | findstr :9000
```

**Frontend Health**:
```bash
# Check if UI server is running
curl http://localhost:5173
```

### Logs

**Backend Logs**:
- Broadcast to all connected WebSocket clients
- Can be captured from WebSocket messages
- Consider adding file logging for production

**Frontend Logs**:
- Browser console (F12 Developer Tools)
- Network tab for WebSocket traffic

### Performance Metrics

Monitor these values over time:
- **Bitrate**: Should be stable around 4000-5000 Kbps
- **Connected Clients**: Track number of dashboards
- **Memory Usage**: Should remain steady (check for leaks)
- **CPU Usage**: Should be low (<10% on modern systems)

## Troubleshooting

### Backend Won't Start

**Error: "gstreamer-1.0.dll not found"**
```cmd
# Add GStreamer to PATH
set PATH=%PATH%;C:\Program Files\gstreamer\1.0\msvc_x86_64\bin
```

**Error: "Address already in use"**
```cmd
# Find and kill process using port 9000
netstat -ano | findstr :9000
taskkill /PID <process_id> /F
```

**Error: "Pipeline failed to start"**
- Check GStreamer plugins are installed
- Verify x264enc is available: `gst-inspect-1.0 x264enc`
- Try simpler pipeline: `videotestsrc ! fakesink`

### UI Won't Connect

**Check WebSocket Connection**:
1. Open browser Developer Tools (F12)
2. Go to Console tab
3. Look for WebSocket connection errors
4. Verify backend is running and showing "Server started on port 9000"

**"ERR_CONNECTION_REFUSED"**:
- Backend is not running
- Wrong port number
- Firewall blocking connection

### No Heartbeat Messages

**Backend shows "Client connected" but UI shows "Disconnected"**:
- Check browser console for JavaScript errors
- Verify WebSocket message format is correct
- Check network tab for WebSocket frames

## Scaling & Extensions

### Supporting Multiple Nodes

To monitor multiple GStreamer nodes:

1. **Backend**: Change port for each node
```cpp
int port = 9001;  // Node 1: 9000, Node 2: 9001, etc.
```

2. **Frontend**: Connect to multiple WebSockets
```typescript
const node1 = new AstraNodeService('ws://localhost:9000');
const node2 = new AstraNodeService('ws://localhost:9001');
```

### Real Capture Source

Replace videotestsrc with real source:

```cpp
// For Blackmagic capture:
g_pipeline = gst_parse_launch(
    "decklinkvideosrc device-number=0 ! "
    "video/x-raw,format=UYVY,width=1920,height=1080,framerate=30/1 ! "
    "videoconvert ! "
    "x264enc bitrate=4000 speed-preset=ultrafast ! "
    "fakesink sync=true",
    &error
);
```

### Database Logging

Add database logging for production:

```cpp
// In bus_callback (monitoring_main.cpp)
case GST_MESSAGE_ERROR: {
    // ... existing code ...

    // Add database logging
    log_to_database(error_msg, "ERROR", timestamp);

    break;
}
```

## Support & Maintenance

### Code Locations

- **WebSocket Server**: [src/api/websocket_native.cpp](src/api/websocket_native.cpp)
- **Main Application**: [monitoring_main.cpp](monitoring_main.cpp)
- **UI Dashboard**: [ui/src/lib/components/MonitoringDashboard.svelte](ui/src/lib/components/MonitoringDashboard.svelte)
- **WebSocket Service**: [ui/src/lib/services/AstraNodeService.ts](ui/src/lib/services/AstraNodeService.ts)

### Reusable Components

From original replay system:
- ✅ WebSocket native implementation
- ✅ Multi-threaded architecture
- ✅ CMake build system
- ✅ Svelte UI infrastructure

## Version History

- **v1.0** (2025-10-30): Initial production release
  - GStreamer pipeline monitoring
  - WebSocket real-time broadcasting
  - Svelte dashboard with TypeScript
  - Multi-threaded C++ backend

## License & Credits

Part of the TiniMoments replay system.
Built for production deployment with GStreamer 1.0+.

---

**For questions or issues**, check:
- [HACKATHON_CHEATSHEET.md](HACKATHON_CHEATSHEET.md) - Quick reference
- [BUILD_MONITORING_MANUAL.md](BUILD_MONITORING_MANUAL.md) - Build troubleshooting
- [MONITORING_QUICKSTART.md](MONITORING_QUICKSTART.md) - Full documentation
