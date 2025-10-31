# Astra Node Monitor - NodeOps Template
# GStreamer-based Application Health Monitoring with Real-time Dashboard

FROM ubuntu:22.04

# Prevent interactive prompts during installation
ENV DEBIAN_FRONTEND=noninteractive

# Install curl first
RUN apt-get update && apt-get install -y curl ca-certificates

# Install Node.js 20 from NodeSource
RUN curl -fsSL https://deb.nodesource.com/setup_20.x | bash -

# Install system dependencies
RUN apt-get update && apt-get install -y \
    wget \
    gnupg \
    git \
    build-essential \
    cmake \
    pkg-config \
    nodejs \
    # GStreamer and dependencies
    libgstreamer1.0-dev \
    libgstreamer-plugins-base1.0-dev \
    libgstreamer-plugins-bad1.0-dev \
    gstreamer1.0-plugins-base \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad \
    gstreamer1.0-plugins-ugly \
    gstreamer1.0-libav \
    gstreamer1.0-tools \
    gstreamer1.0-x \
    gstreamer1.0-alsa \
    gstreamer1.0-gl \
    gstreamer1.0-gtk3 \
    gstreamer1.0-qt5 \
    gstreamer1.0-pulseaudio \
    # X11 for screen capture
    xvfb \
    x11vnc \
    fluxbox \
    # WebSocket library dependencies
    libssl-dev \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

# Install libwebsockets from source
RUN cd /tmp && \
    wget https://github.com/warmcat/libwebsockets/archive/v4.3.3.tar.gz && \
    tar -xzf v4.3.3.tar.gz && \
    cd libwebsockets-4.3.3 && \
    mkdir build && cd build && \
    cmake .. -DLWS_WITH_SSL=ON -DLWS_WITHOUT_TESTAPPS=ON && \
    make -j$(nproc) && \
    make install && \
    ldconfig && \
    rm -rf /tmp/libwebsockets-4.3.3 /tmp/v4.3.3.tar.gz

# Set working directory
WORKDIR /app

# Copy project files
COPY . .

# Build the C++ monitoring backend
RUN mkdir -p build && cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    cmake --build . --config Release --target astra_monitoring -j$(nproc)

# Build the UI
RUN cd ui && \
    npm install && \
    npm run build

# Expose ports
# 9000: WebSocket backend for monitoring data
# 5173: Vite dev server (for development)
# 4173: Vite preview server (for production)
EXPOSE 9000 5173 4173

# Create startup script
RUN echo '#!/bin/bash\n\
# Start virtual display for screen capture\n\
export DISPLAY=:99\n\
Xvfb :99 -screen 0 1920x1080x24 &\n\
sleep 2\n\
\n\
# Start window manager\n\
fluxbox &\n\
sleep 1\n\
\n\
# Start demo pattern (opens Firefox showing a test pattern)\n\
echo "Starting demo video pattern..."\n\
gst-launch-1.0 videotestsrc pattern=smpte ! ximagesink &\n\
sleep 2\n\
\n\
# Start monitoring backend\n\
echo "Starting Astra monitoring backend..."\n\
cd /app/build/bin\n\
export GST_PLUGIN_PATH=/usr/lib/x86_64-linux-gnu/gstreamer-1.0\n\
./astra_monitoring &\n\
BACKEND_PID=$!\n\
sleep 3\n\
\n\
# Start UI server\n\
echo "Starting web dashboard..."\n\
cd /app/ui\n\
npm run preview -- --host 0.0.0.0 --port 4173 &\n\
UI_PID=$!\n\
\n\
echo ""\n\
echo "================================="\n\
echo "Astra Node Monitor is running!"\n\
echo "================================="\n\
echo ""\n\
echo "Web Dashboard: http://localhost:4173"\n\
echo "WebSocket API: ws://localhost:9000"\n\
echo ""\n\
echo "Press Ctrl+C to stop"\n\
echo "================================="\n\
echo ""\n\
\n\
# Wait for both processes\n\
wait $BACKEND_PID $UI_PID\n\
' > /app/start.sh && chmod +x /app/start.sh

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=40s --retries=3 \
  CMD curl -f http://localhost:4173/ || exit 1

# Start the application
CMD ["/app/start.sh"]
