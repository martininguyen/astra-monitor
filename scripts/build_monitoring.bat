@echo off
REM Quick build script for Astra Monitoring Application
REM For Windows with Visual Studio

echo ================================
echo Astra Monitoring - Quick Build
echo ================================
echo.

REM Backup existing CMakeLists.txt if it exists
if exist CMakeLists.txt (
    echo Backing up existing CMakeLists.txt...
    copy /Y CMakeLists.txt CMakeLists.txt.backup >nul
)

REM Copy monitoring CMakeLists
echo Preparing build configuration...
copy /Y CMakeLists_monitoring.txt CMakeLists.txt >nul

REM Create build directory
if not exist "build-monitoring" mkdir build-monitoring

echo [1/3] Configuring CMake...
cmake -S . -B build-monitoring -G "Visual Studio 17 2022" -A x64

if %errorlevel% neq 0 (
    echo ERROR: CMake configuration failed!
    echo Make sure you have:
    echo   - Visual Studio 2022 installed
    echo   - GStreamer installed and in PATH

    REM Restore backup
    if exist CMakeLists.txt.backup (
        copy /Y CMakeLists.txt.backup CMakeLists.txt >nul
        del CMakeLists.txt.backup
    )
    pause
    exit /b 1
)

echo.
echo [2/3] Building project...
cmake --build build-monitoring --config Release

if %errorlevel% neq 0 (
    echo ERROR: Build failed!

    REM Restore backup
    if exist CMakeLists.txt.backup (
        copy /Y CMakeLists.txt.backup CMakeLists.txt >nul
        del CMakeLists.txt.backup
    )
    pause
    exit /b 1
)

REM Restore original CMakeLists.txt
if exist CMakeLists.txt.backup (
    echo Restoring original CMakeLists.txt...
    copy /Y CMakeLists.txt.backup CMakeLists.txt >nul
    del CMakeLists.txt.backup
)

echo.
echo [3/3] Build complete!
echo.
echo Executable location: build-monitoring\bin\Release\astra_monitoring.exe
echo.
echo To run the application:
echo   cd build-monitoring\bin\Release
echo   astra_monitoring.exe
echo.
echo Then open the UI:
echo   cd ui
echo   npm run dev
echo.
pause
