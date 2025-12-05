#!/bin/bash

# Tapo View Build Script
# This script builds the tapo-view application

set -e

BUILD_DIR="build"
BUILD_TYPE="Release"

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --debug)
            BUILD_TYPE="Debug"
            shift
            ;;
        --clean)
            rm -rf "$BUILD_DIR"
            shift
            ;;
        *)
            echo "Unknown option: $1"
            echo "Usage: $0 [--debug] [--clean]"
            exit 1
            ;;
    esac
done

echo "=== Tapo View Build Script ==="
echo "Build type: $BUILD_TYPE"

# Check for required dependencies
echo ""
echo "Checking dependencies..."

check_command() {
    if ! command -v "$1" &> /dev/null; then
        echo "ERROR: $1 is not installed"
        return 1
    fi
    echo "  ✓ $1 found"
    return 0
}

DEPS_OK=true

check_command cmake || DEPS_OK=false
check_command make || DEPS_OK=false
check_command ffmpeg || DEPS_OK=false
check_command mpv || DEPS_OK=false

# Check for Qt6
if ! pkg-config --exists Qt6Core 2>/dev/null; then
    echo "  ✗ Qt6 not found via pkg-config, checking cmake..."
    # CMake will handle Qt6 detection
fi

# Check for GStreamer
if pkg-config --exists gstreamer-1.0 2>/dev/null; then
    echo "  ✓ GStreamer found"
else
    echo "  ✗ GStreamer not found"
    DEPS_OK=false
fi

if [ "$DEPS_OK" = false ]; then
    echo ""
    echo "Missing dependencies! On Arch Linux, install with:"
    echo "  sudo pacman -S qt6-base qt6-multimedia gstreamer gst-plugins-base gst-plugins-good gst-plugins-bad gst-plugins-ugly ffmpeg mpv cmake make"
    exit 1
fi

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
echo ""
echo "Configuring..."
cmake -DCMAKE_BUILD_TYPE="$BUILD_TYPE" ..

# Build
echo ""
echo "Building..."
make -j$(nproc)

echo ""
echo "=== Build Complete ==="
echo "Binary location: $BUILD_DIR/tapo-view"
echo ""
echo "To run the application:"
echo "  ./build/tapo-view"
echo ""
echo "To install system-wide:"
echo "  sudo cp build/tapo-view /usr/local/bin/"
