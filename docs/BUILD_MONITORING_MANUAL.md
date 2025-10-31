# Manual Build Instructions for Monitoring App

If `build_monitoring.bat` fails, follow these manual steps:

## Option 1: Use Visual Studio Developer Command Prompt

1. Open **x64 Native Tools Command Prompt for VS 2022** (or your VS version)
   - Search for it in Windows Start Menu
   - Or for VS 2019: "x64 Native Tools Command Prompt for VS 2019"

2. Navigate to project directory:
```cmd
cd C:\Users\marti\Documents\Projects\TiniMoments
```

3. Temporarily use the monitoring CMakeLists:
```cmd
copy CMakeLists_monitoring.txt CMakeLists.txt
```

4. Configure and build:
```cmd
mkdir build-monitoring
cd build-monitoring
cmake .. -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

5. Restore original CMakeLists:
```cmd
cd ..
git restore CMakeLists.txt
```
(or manually copy back your backup)

## Option 2: Detect Your Visual Studio Version

Run this to find your VS version:
```cmd
where cl
```

This will show your compiler location. Then use the appropriate generator:

**For Visual Studio 2022:**
```cmd
cmake .. -G "Visual Studio 17 2022" -A x64
```

**For Visual Studio 2019:**
```cmd
cmake .. -G "Visual Studio 16 2019" -A x64
```

**For Visual Studio 2017:**
```cmd
cmake .. -G "Visual Studio 15 2017" -A x64
```

## Option 3: Use Existing Build System

If your main project already builds successfully, you can add the monitoring app to it:

1. Edit your main `CMakeLists.txt`

2. Add at the bottom:
```cmake
# Optional: Monitoring application
option(BUILD_MONITORING "Build the monitoring application" OFF)

if(BUILD_MONITORING)
    add_executable(astra_monitoring
        monitoring_main.cpp
        src/api/websocket_native.cpp
    )

    target_include_directories(astra_monitoring PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${GSTREAMER_INCLUDE_DIRS}
    )

    target_link_libraries(astra_monitoring
        ${GSTREAMER_LIBRARIES}
        ws2_32
        wsock32
    )
endif()
```

3. Build with:
```cmd
cmake -DBUILD_MONITORING=ON ..
cmake --build . --target astra_monitoring
```

## Common Errors & Fixes

### Error: "No CMAKE_CXX_COMPILER could be found"

**Solution:** Use Visual Studio Developer Command Prompt (see Option 1)

### Error: "Could not find GStreamer"

**Solution:** Ensure GStreamer is in PATH:
```cmd
set PATH=%PATH%;C:\gstreamer\1.0\msvc_x86_64\bin
set PKG_CONFIG_PATH=C:\gstreamer\1.0\msvc_x86_64\lib\pkgconfig
```

Adjust path based on your GStreamer installation location.

### Error: "Cannot open include file 'gst/gst.h'"

**Solution:** GStreamer development files not found. Install GStreamer development installer or set:
```cmd
set GSTREAMER_1_0_ROOT_MSVC_X86_64=C:\gstreamer\1.0\msvc_x86_64
```

### Error: websocket_native.cpp compile errors

**Solution:** Make sure `HAVE_NATIVE_WEBSOCKETS` is defined. In CMakeLists_monitoring.txt line 11:
```cmake
add_definitions(-DHAVE_NATIVE_WEBSOCKETS)
```

## Quick Test Without Building

If you just want to test the UI without the C++ backend:

1. Create a mock server using Node.js:
```javascript
// mock-server.js
const WebSocket = require('ws');
const wss = new WebSocket.Server({ port: 9000 });

wss.on('connection', (ws) => {
  console.log('Client connected');

  // Send heartbeat every second
  setInterval(() => {
    ws.send(JSON.stringify({
      type: 'node_status',
      payload: {
        status: 'ONLINE',
        pipelineState: 'PLAYING',
        uptimeSeconds: Math.floor(Math.random() * 3600),
        bitrateKbps: 4000 + Math.floor(Math.random() * 1000)
      }
    }));
  }, 1000);
});

console.log('Mock server running on ws://localhost:9000');
```

2. Run:
```cmd
npm install ws
node mock-server.js
```

3. Start UI:
```cmd
cd ui
npm run dev
```

This lets you demo the UI without building the C++ backend!

## Verify Build Success

After successful build, you should see:
```
build-monitoring/
└── bin/
    └── Release/
        └── astra_monitoring.exe
```

Run it:
```cmd
cd build-monitoring\bin\Release
astra_monitoring.exe
```

Expected output:
```
=== Astra Monitoring System ===
Starting up...
[WEBSOCKET] Server started on port 9000
[GSTREAMER] Thread started
[HEARTBEAT] Thread started
[GSTREAMER] Pipeline started successfully

[READY] All systems operational!
Press Ctrl+C to stop...

Connect your dashboard to: ws://localhost:9000
=================================
```
