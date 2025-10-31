# Simplified CMakeLists for Monitoring Application
# Quick hackathon build - minimal dependencies

cmake_minimum_required(VERSION 3.15)
project(AstraMonitoring)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Platform detection
add_definitions(-DHAVE_NATIVE_WEBSOCKETS)  # Enable native WebSocket support
add_definitions(-DHAVE_BORINGSSL)  # Enable OpenSSL/BoringSSL for WebSocket handshake

if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0601)
    add_definitions(-DNOMINMAX)  # Prevent min/max macro conflicts
endif()

# Find GStreamer (Windows-specific approach)
if(WIN32)
    # GStreamer is typically installed in Program Files
    set(GSTREAMER_ROOT "C:/Program Files/gstreamer/1.0/msvc_x86_64")

    if(EXISTS "${GSTREAMER_ROOT}")
        set(GSTREAMER_INCLUDE_DIRS "${GSTREAMER_ROOT}/include/gstreamer-1.0" "${GSTREAMER_ROOT}/include/glib-2.0" "${GSTREAMER_ROOT}/lib/glib-2.0/include")
        set(GSTREAMER_LIBRARY_DIRS "${GSTREAMER_ROOT}/lib")
        set(GSTREAMER_LIBRARIES gstreamer-1.0 gobject-2.0 glib-2.0)
        message(STATUS "Found GStreamer at: ${GSTREAMER_ROOT}")
    else()
        message(FATAL_ERROR "GStreamer not found at ${GSTREAMER_ROOT}")
    endif()
else()
    # Linux: Use PkgConfig
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GSTREAMER REQUIRED gstreamer-1.0)
endif()

# Find OpenSSL for WebSocket handshake crypto
find_package(OpenSSL REQUIRED)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}
    ${GSTREAMER_INCLUDE_DIRS}
    ${OPENSSL_INCLUDE_DIR}
)

# Link directories
link_directories(
    ${GSTREAMER_LIBRARY_DIRS}
)

# Source files
set(MONITORING_SOURCES
    src/monitoring_main.cpp
    src/api/websocket_native.cpp
)

# Create executable
add_executable(astra_monitoring ${MONITORING_SOURCES})

# Link libraries
target_link_libraries(astra_monitoring
    ${GSTREAMER_LIBRARIES}
    OpenSSL::SSL
    OpenSSL::Crypto
)

# Windows-specific socket libraries
if(WIN32)
    target_link_libraries(astra_monitoring
        ws2_32
        wsock32
    )
endif()

# Copy to build directory
set_target_properties(astra_monitoring PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Print configuration
message(STATUS "=== Astra Monitoring Build Configuration ===")
message(STATUS "Platform: ${CMAKE_SYSTEM_NAME}")
message(STATUS "GStreamer Include: ${GSTREAMER_INCLUDE_DIRS}")
message(STATUS "GStreamer Libraries: ${GSTREAMER_LIBRARIES}")
message(STATUS "==========================================")
