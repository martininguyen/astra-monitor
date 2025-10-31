# Building Astra Node Monitor

## Prerequisites

### Windows
- Visual Studio 2022 with C++ development tools
- CMake 3.15 or later
- GStreamer 1.0 MSVC runtime (installed at `C:\Program Files\gstreamer\1.0\msvc_x86_64`)
- Node.js 18+ (for UI development)

### Linux
- GCC/Clang with C++17 support
- CMake 3.15 or later
- GStreamer development packages: `sudo apt install libgstreamer1.0-dev pkg-config`
- Node.js 18+ (for UI development)

---

## Build Instructions

### Windows

```bash
# Navigate to astra-monitor folder
cd astra-monitor

# Create build directory
mkdir build
cd build

# Generate Visual Studio project
cmake .. -G "Visual Studio 17 2022"

# Build Release version
cmake --build . --config Release

# Executable will be in: build/bin/Release/astra_monitoring.exe
```

### Linux

```bash
# Navigate to astra-monitor folder
cd astra-monitor

# Create build directory
mkdir build
cd build

# Generate Makefiles
cmake ..

# Build
make -j$(nproc)

# Executable will be in: build/bin/astra_monitoring
```

---

## Building the UI

```bash
# Navigate to UI folder
cd astra-monitor/ui

# Install dependencies
npm install

# Development server (port 5173)
npm run dev

# Production build (outputs to ui/dist/)
npm run build

# Preview production build (port 4173)
npm run preview
```

---

## Running the Application

### Option 1: Using Scripts (Windows)

```bash
# From astra-monitor root
cd scripts
./run_monitoring.bat
```

### Option 2: Manual Execution

```bash
# Terminal 1: Start backend
cd astra-monitor/build/bin/Release
./astra_monitoring.exe

# Terminal 2: Start UI (development)
cd astra-monitor/ui
npm run dev
```

Access dashboard at: `http://localhost:5173` (dev) or `http://localhost:4173` (production)

---

## Docker Build

```bash
# Navigate to astra-monitor folder
cd astra-monitor

# Build Docker image
docker build -t astra-monitor .

# Or use the build script
./build_docker.bat  # Windows
./build_docker.sh   # Linux

# Run container
docker run -d -p 9000:9000 -p 4173:4173 astra-monitor
```

---

## Troubleshooting

### Windows: GStreamer not found

Ensure GStreamer is installed at: `C:\Program Files\gstreamer\1.0\msvc_x86_64`

Download from: https://gstreamer.freedesktop.org/download/

### Linux: pkg-config error

Install pkg-config:
```bash
sudo apt install pkg-config
```

### WebSocket connection failed

Ensure backend is running on port 9000 and firewall allows the connection.

### UI build fails

Clear node_modules and reinstall:
```bash
cd ui
rm -rf node_modules package-lock.json
npm install
```

---

## Build Outputs

- **Backend**: `build/bin/Release/astra_monitoring.exe` (Windows) or `build/bin/astra_monitoring` (Linux)
- **UI (dev)**: Runs on `http://localhost:5173`
- **UI (production)**: Static files in `ui/dist/`, served on port 4173
- **Docker image**: Complete self-contained application with both backend and UI
