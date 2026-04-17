#!/bin/bash
set -e

echo "=== Building C++ plugins in WSL ==="

# 1. Check/install dependencies
if ! command -v g++-14 &> /dev/null; then
    echo "Installing GCC 14..."
    sudo apt update
    sudo apt install -y g++-14 gcc-14 cmake ninja-build zlib1g-dev libbz2-dev
fi

# 2. Clean and create build directory
rm -rf build_wsl
mkdir -p build_wsl
cd build_wsl

# 3. Generate CMake with plugins only
cmake .. \
    -G Ninja \
    -DCMAKE_CXX_COMPILER=g++-14 \
    -DCMAKE_C_COMPILER=gcc-14 \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_PLUGINS_ONLY=ON

# 4. Build plugins
ninja

echo "=== Copying plugins to Windows directory ==="

# 5. Copy .so files to Windows project
WIN_PLUGINS_DIR="/mnt/d/work/Projects/GenomicStreamEngine/genomic_stream_engine/target/plugins"
mkdir -p "$WIN_PLUGINS_DIR"

# Find and copy all .so files from cpp_plugins
find . -name "*.so" -exec cp {} "$WIN_PLUGINS_DIR/" \; 2>/dev/null || true
# Also copy from direct cpp_plugins dir if exists
cp cpp_plugins/*.so "$WIN_PLUGINS_DIR/" 2>/dev/null || true

echo "=== WSL build complete ==="
echo "Plugins copied to: $WIN_PLUGINS_DIR"
ls -la "$WIN_PLUGINS_DIR/"
