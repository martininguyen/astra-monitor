@echo off
REM Production Astra Monitoring Application Launcher
REM Automatically sets up GStreamer environment and runs the application

echo ================================
echo Astra Monitoring - Production
echo ================================
echo.

REM Add GStreamer to PATH
set "PATH=%PATH%;C:\Program Files\gstreamer\1.0\msvc_x86_64\bin"

REM Set GStreamer plugin path
set "GST_PLUGIN_PATH=%CD%\build\Release\lib\gstreamer-1.0"

REM Check if executable exists
if not exist "build\Release\astra_monitoring.exe" (
    echo ERROR: astra_monitoring.exe not found!
    echo Please build the application first:
    echo   cmake --build build --target astra_monitoring --config Release
    echo.
    pause
    exit /b 1
)

REM Copy DLLs and plugins if not already present
if not exist "build\Release\gstreamer-1.0-0.dll" (
    echo First run: Copying GStreamer DLLs and plugins...
    call copy_gstreamer_dlls.bat
    call copy_gstreamer_plugins.bat
    echo.
)

echo Starting Astra Monitoring System...
echo Backend will run on: ws://localhost:9000
echo.
echo Open your browser to http://localhost:5173 for the UI
echo (Make sure to run 'npm run dev' in the ui/ folder first)
echo.
echo Press Ctrl+C to stop the server
echo ================================
echo.

cd build\Release
astra_monitoring.exe
