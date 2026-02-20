#!/usr/bin/env bash
# CAN Bus Analyzer - install dependencies and build.
# Run from project root: ./setup.sh  (or: bash setup.sh)
# Do not run the whole script with sudo; it will prompt for your password when installing packages.
# Creates a desktop launcher that runs the executable directly.

set -e
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"
BUILD_DIR="${SCRIPT_DIR}/build"
EXEC_NAME="canbus-analyzer"

echo "=== CAN Bus Analyzer setup ==="

if command -v apt-get &>/dev/null; then
    echo "Installing packages (apt)..."
    sudo apt-get update -qq
    sudo apt-get install -y -qq \
        build-essential \
        cmake \
        ninja-build \
        libfltk1.3-dev \
        libsqlite3-dev \
        libx11-dev
elif command -v dnf &>/dev/null; then
    echo "Installing packages (dnf)..."
    sudo dnf install -y \
        gcc-c++ \
        cmake \
        ninja-build \
        fltk-devel \
        sqlite-devel \
        libX11-devel
elif command -v pacman &>/dev/null; then
    echo "Installing packages (pacman)..."
    sudo pacman -Sy --noconfirm --needed \
        base-devel cmake ninja fltk sqlite
else
    echo "Please install: FLTK 1.3, SQLite3, CMake, Ninja"
    exit 1
fi

echo "Building..."
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
cmake -G Ninja ..
ninja
chmod +x "$BUILD_DIR/$EXEC_NAME"

LAUNCHER_DIR="${HOME}/.local/share/applications"
mkdir -p "$LAUNCHER_DIR"
cat > "${LAUNCHER_DIR}/canbus-analyzer.desktop" << EOF
[Desktop Entry]
Type=Application
Name=CAN Bus Analyzer
Comment=Monitor and log CAN bus data from Arduino
Exec=$BUILD_DIR/$EXEC_NAME
Path=$SCRIPT_DIR
Icon=utilities-terminal
Terminal=false
Categories=Utility;Development;
EOF
echo "Desktop launcher created. Run: $BUILD_DIR/$EXEC_NAME"
echo "Or open 'CAN Bus Analyzer' from your application menu."
