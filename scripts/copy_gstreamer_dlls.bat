@echo off
REM Copy GStreamer DLLs to executable directory

echo Copying GStreamer DLLs to build\Release...

xcopy "C:\Program Files\gstreamer\1.0\msvc_x86_64\bin\*.dll" "build\Release\" /Y /Q

echo Done!
echo.
echo GStreamer DLLs have been copied to build\Release\
