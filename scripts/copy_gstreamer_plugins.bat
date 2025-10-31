@echo off
REM Copy GStreamer plugins to executable directory

echo Copying GStreamer plugins...

if not exist "build\Release\lib" mkdir "build\Release\lib"
if not exist "build\Release\lib\gstreamer-1.0" mkdir "build\Release\lib\gstreamer-1.0"

xcopy "C:\Program Files\gstreamer\1.0\msvc_x86_64\lib\gstreamer-1.0\*.dll" "build\Release\lib\gstreamer-1.0\" /Y /Q

echo Done!
echo.
echo GStreamer plugins copied to build\Release\lib\gstreamer-1.0\
