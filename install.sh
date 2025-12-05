#!/bin/bash
#
# Tapo View Installation Script for Arch Linux
# This script builds and installs tapo-view system-wide
#

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Installation paths
PREFIX="${PREFIX:-/usr/local}"
BIN_DIR="${PREFIX}/bin"
ICON_DIR="/usr/share/icons/hicolor"
DESKTOP_DIR="/usr/share/applications"

# Get script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

print_header() {
    echo -e "${BLUE}"
    echo "╔════════════════════════════════════════════════════════════╗"
    echo "║                    Tapo View Installer                     ║"
    echo "║     Qt6 RTSP Camera Viewer for Arch Linux                  ║"
    echo "╚════════════════════════════════════════════════════════════╝"
    echo -e "${NC}"
}

print_step() {
    echo -e "${GREEN}[*]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[!]${NC} $1"
}

print_error() {
    echo -e "${RED}[✗]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[✓]${NC} $1"
}

check_root() {
    if [[ $EUID -ne 0 ]]; then
        print_error "This script must be run as root (use sudo)"
        exit 1
    fi
}

check_dependencies() {
    print_step "Checking dependencies..."
    
    local missing_deps=()
    local required_packages=(
        "qt6-base"
        "qt6-multimedia"
        "gstreamer"
        "gst-plugins-base"
        "gst-plugins-good"
        "gst-plugins-bad"
        "gst-plugins-ugly"
        "ffmpeg"
        "cmake"
        "make"
    )
    
    for pkg in "${required_packages[@]}"; do
        if ! pacman -Qi "$pkg" &>/dev/null; then
            missing_deps+=("$pkg")
        fi
    done
    
    if [[ ${#missing_deps[@]} -gt 0 ]]; then
        print_warning "Missing dependencies: ${missing_deps[*]}"
        echo ""
        read -p "Would you like to install them now? [y/N] " -n 1 -r
        echo ""
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            print_step "Installing dependencies..."
            pacman -S --needed "${missing_deps[@]}"
        else
            print_error "Cannot continue without required dependencies."
            exit 1
        fi
    else
        print_success "All dependencies are installed"
    fi
}

build_application() {
    print_step "Building tapo-view..."
    
    cd "$SCRIPT_DIR"
    
    # Create build directory
    if [[ -d "build" ]]; then
        rm -rf build
    fi
    mkdir -p build
    cd build
    
    # Configure with cmake
    cmake .. -DCMAKE_BUILD_TYPE=Release
    
    # Build
    make -j$(nproc)
    
    if [[ -f "tapo-view" ]]; then
        print_success "Build completed successfully"
    else
        print_error "Build failed - executable not found"
        exit 1
    fi
    
    cd "$SCRIPT_DIR"
}

install_binary() {
    print_step "Installing binary to ${BIN_DIR}..."
    
    install -Dm755 "${SCRIPT_DIR}/build/tapo-view" "${BIN_DIR}/tapo-view"
    
    print_success "Binary installed"
}

install_icon() {
    print_step "Installing icon..."
    
    # Install SVG icon to multiple sizes for compatibility
    local icon_sizes=(16 22 24 32 48 64 128 256 512)
    
    # Install the scalable SVG
    install -Dm644 "${SCRIPT_DIR}/tapo-view.svg" "${ICON_DIR}/scalable/apps/tapo-view.svg"
    print_success "Scalable SVG icon installed"
    
    # Check if rsvg-convert is available for generating PNG icons
    if command -v rsvg-convert &>/dev/null; then
        print_step "Generating PNG icons for various sizes..."
        for size in "${icon_sizes[@]}"; do
            local icon_path="${ICON_DIR}/${size}x${size}/apps"
            mkdir -p "$icon_path"
            rsvg-convert -w "$size" -h "$size" "${SCRIPT_DIR}/tapo-view.svg" -o "${icon_path}/tapo-view.png"
        done
        print_success "PNG icons generated"
    else
        print_warning "rsvg-convert not found - only SVG icon installed"
        print_warning "Install librsvg for PNG icons: pacman -S librsvg"
    fi
}

install_desktop_file() {
    print_step "Installing desktop file..."
    
    install -Dm644 "${SCRIPT_DIR}/tapo-view.desktop" "${DESKTOP_DIR}/tapo-view.desktop"
    
    print_success "Desktop file installed"
}

update_caches() {
    print_step "Updating icon cache..."
    
    if command -v gtk-update-icon-cache &>/dev/null; then
        gtk-update-icon-cache -f -t "${ICON_DIR}" 2>/dev/null || true
    fi
    
    if command -v update-desktop-database &>/dev/null; then
        update-desktop-database "${DESKTOP_DIR}" 2>/dev/null || true
    fi
    
    print_success "Caches updated"
}

show_uninstall_info() {
    echo ""
    echo -e "${BLUE}To uninstall tapo-view, run:${NC}"
    echo "  sudo rm ${BIN_DIR}/tapo-view"
    echo "  sudo rm ${DESKTOP_DIR}/tapo-view.desktop"
    echo "  sudo rm ${ICON_DIR}/scalable/apps/tapo-view.svg"
    echo "  sudo rm ${ICON_DIR}/*/apps/tapo-view.png 2>/dev/null"
    echo ""
}

main() {
    print_header
    
    # Check if running as root
    check_root
    
    # Check and install dependencies
    check_dependencies
    
    # Build the application
    build_application
    
    # Install components
    install_binary
    install_icon
    install_desktop_file
    
    # Update system caches
    update_caches
    
    echo ""
    echo -e "${GREEN}╔════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${GREEN}║           Installation completed successfully!             ║${NC}"
    echo -e "${GREEN}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""
    echo "You can now launch Tapo View from:"
    echo "  • Application menu (under AudioVideo/Multimedia)"
    echo "  • Terminal: tapo-view"
    echo ""
    
    show_uninstall_info
}

# Handle command line arguments
case "${1:-}" in
    --help|-h)
        echo "Tapo View Installation Script"
        echo ""
        echo "Usage: sudo ./install.sh [OPTIONS]"
        echo ""
        echo "Options:"
        echo "  --help, -h       Show this help message"
        echo "  --uninstall, -u  Uninstall tapo-view"
        echo ""
        exit 0
        ;;
    --uninstall|-u)
        check_root
        print_header
        print_step "Uninstalling tapo-view..."
        rm -f "${BIN_DIR}/tapo-view"
        rm -f "${DESKTOP_DIR}/tapo-view.desktop"
        rm -f "${ICON_DIR}/scalable/apps/tapo-view.svg"
        rm -f ${ICON_DIR}/*/apps/tapo-view.png 2>/dev/null || true
        update_caches
        print_success "Tapo View has been uninstalled"
        exit 0
        ;;
    *)
        main
        ;;
esac
