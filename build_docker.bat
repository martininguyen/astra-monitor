@echo off
REM Docker Build and Publish Script for NodeOps Submission (Windows)

echo ================================
echo Astra Node Monitor - Docker Build
echo ================================
echo.

REM Configuration - UPDATE THESE
set DOCKER_USERNAME=YOUR_DOCKERHUB_USERNAME
set IMAGE_NAME=astra-monitor
set VERSION=1.0.0

REM Full image name
set FULL_IMAGE=%DOCKER_USERNAME%/%IMAGE_NAME%:%VERSION%
set LATEST_IMAGE=%DOCKER_USERNAME%/%IMAGE_NAME%:latest

echo Building Docker image...
echo Image: %FULL_IMAGE%
echo.

REM Build the image
docker build -t %FULL_IMAGE% -t %LATEST_IMAGE% .

if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Docker build failed!
    pause
    exit /b 1
)

echo.
echo ✅ Build complete!
echo.
echo To test the image locally:
echo   docker run -d -p 9000:9000 -p 4173:4173 --name astra-test %LATEST_IMAGE%
echo   start http://localhost:4173
echo.

set /p PUSH="Do you want to push to Docker Hub? (y/n): "

if /i "%PUSH%"=="y" (
    echo.
    echo Logging in to Docker Hub...
    docker login

    echo.
    echo Pushing %FULL_IMAGE%...
    docker push %FULL_IMAGE%

    echo.
    echo Pushing %LATEST_IMAGE%...
    docker push %LATEST_IMAGE%

    echo.
    echo ================================
    echo ✅ SUCCESS!
    echo ================================
    echo.
    echo Your image is now available at:
    echo   docker pull %LATEST_IMAGE%
    echo.
    echo Next steps:
    echo 1. Go to https://cloud.nodeops.network/marketplace
    echo 2. Submit your template with image: %LATEST_IMAGE%
    echo 3. Add the marketplace URL to SUBMISSION.md
    echo.
) else (
    echo.
    echo Skipping Docker Hub push.
    echo You can push later with:
    echo   docker push %FULL_IMAGE%
    echo   docker push %LATEST_IMAGE%
)

echo.
echo Build script complete!
pause
