# 🏃 Hackathon Cheat Sheet - Get Running in 2 Minutes!

## 🎯 Three Ways to Run (Pick One!)

### ⚡ FASTEST: Mock Server (Recommended for Demo!)

**No build needed! UI only.**

```cmd
npm install ws
node mock-server.js
```

In another terminal:
```cmd
cd ui
npm install
npm run dev
```

**Time: 2 minutes** | **Demo-ready: YES** | **GStreamer: NO**

---

### 🔧 FULL: C++ Backend + Real GStreamer

**Complete system with real pipeline.**

```cmd
build_monitoring.bat
```

Wait for build... then:
```cmd
cd build-monitoring\bin\Release
astra_monitoring.exe
```

In another terminal:
```cmd
cd ui
npm run dev
```

**Time: 5-10 minutes** | **Demo-ready: YES** | **GStreamer: YES**

---

### 🛠️ MANUAL: If Build Script Fails

See [BUILD_MONITORING_MANUAL.md](BUILD_MONITORING_MANUAL.md) for:
- Using Visual Studio Developer Command Prompt
- Detecting your VS version
- Manual CMake commands
- Troubleshooting

---

## 📋 Quick Fixes for Common Errors

| Error | Solution |
|-------|----------|
| `No CMAKE_CXX_COMPILER` | Use VS Developer Command Prompt (see manual) |
| `Could not find GStreamer` | Add to PATH: `C:\gstreamer\1.0\msvc_x86_64\bin` |
| `websocket_native.cpp error` | Make sure using VS Developer Command Prompt |
| **Just need UI demo?** | **Use mock server! (Option 1)** |

---

## 🎬 Demo Flow (Once Running)

1. **Backend shows:**
   ```
   [WEBSOCKET] Server started on port 9000
   [GSTREAMER] Pipeline started successfully
   [READY] All systems operational!
   ```

2. **Open UI:** http://localhost:5173

3. **Dashboard shows:**
   - ✅ Green "ONLINE" status
   - ✅ Uptime counting up
   - ✅ Bitrate ~4000-5000 Kbps
   - ✅ "1 connected" monitor

4. **Demo the trigger:**
   - Click "Simulate Error" button
   - Watch ERROR appear in event log
   - Status briefly turns red
   - Recovers automatically

---

## 📁 Key Files

| File | Purpose |
|------|---------|
| `monitoring_main.cpp` | C++ backend (GStreamer + WebSocket) |
| `mock-server.js` | Node.js mock (no build needed!) |
| `ui/src/lib/components/MonitoringDashboard.svelte` | Dashboard UI |
| `build_monitoring.bat` | Automated build script |
| `MONITORING_QUICKSTART.md` | Full documentation |
| `BUILD_MONITORING_MANUAL.md` | Troubleshooting guide |

---

## 🚨 Emergency: Just Need Demo NOW?

**Use the mock server!** No C++ build required:

```cmd
npm install ws && node mock-server.js
```

Then in another terminal:
```cmd
cd ui && npm install && npm run dev
```

**Done!** Open http://localhost:5173 and you have a working demo.

The mock server looks identical to the real backend for presentation purposes!

---

## 💡 What to Show in Your Hackathon Presentation

1. **Real-time Monitoring:**
   - "Watch this status update every second"
   - "See the uptime and bitrate changing live"

2. **Event Logging:**
   - Click "Simulate Error"
   - "The system instantly broadcasts alerts to all connected dashboards"

3. **Multi-Client:**
   - Open dashboard in another browser tab
   - "See the client count increase - this can monitor from multiple locations"

4. **Architecture:**
   - "This is a lightweight WebSocket server with a GStreamer pipeline"
   - "It broadcasts JSON messages following a simple protocol"
   - "The UI is reactive Svelte with real-time stores"

5. **Hackathon Story:**
   - "I had an existing replay system with WebSocket infrastructure"
   - "I frankensteined it into this monitoring app in under 3 hours"
   - "Reused 80% of the WebSocket code - only had to simplify the pipeline"

---

## 🏆 Hackathon Win Tips

- ✅ Use the mock server for reliable demos
- ✅ Have both open: show "real" backend + UI
- ✅ Emphasize the 3-message protocol design (clean architecture)
- ✅ Show the code is simple (monitoring_main.cpp ~400 lines)
- ✅ Mention it's production-ready with small tweaks

Good luck! 🚀
