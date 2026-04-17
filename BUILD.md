# Building Genomic Stream Engine

This document describes how to build the project using CMake.

## Quick Start

### Using CMake Presets (Recommended)

```bash
# List available presets
cmake --list-presets

# Configure and build (Windows)
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release

# Configure and build (Linux)
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release

# Configure and build (macOS)
cmake --preset macos-clang-release
cmake --build --preset macos-clang-release
```

### Manual CMake Configuration

```bash
# Create build directory
mkdir build && cd build

# Configure with all options
cmake .. -DCMAKE_BUILD_TYPE=Release \
         -DGSE_BUILD_TESTS=ON \
         -DGSE_BUILD_PLUGINS=ON \
         -DGSE_BUILD_GENERATORS=ON \
         -DGSE_USE_SEQAN3=ON

# Build
cmake --build . --parallel

# Run tests
ctest --parallel
```

## Dependencies

The CMake build system automatically manages most dependencies using `FetchContent`:

| Dependency | Method | Required | Notes |
|------------|--------|----------|-------|
| nlohmann/json | FetchContent | Yes | Auto-downloaded |
| SeqAn3 | FetchContent | No | Auto-downloaded if `GSE_USE_SEQAN3=ON` |
| GoogleTest | FetchContent | No | Auto-downloaded if `GSE_BUILD_TESTS=ON` |
| zlib | find_package | No | System package or bundled |
| Qt6 | find_package | No | Required only for GUI |
| HTSlib | find_package | No | Required only for full BAM support |

### Installing System Dependencies

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    zlib1g-dev \
    libhts-dev \
    qt6-base-dev \
    qt6-charts-dev
```

#### macOS (Homebrew)
```bash
brew install cmake ninja zlib htslib qt@6
```

#### Windows (vcpkg)
```powershell
vcpkg install zlib htslib nlohmann-json
```

## Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `GSE_BUILD_TESTS` | ON | Build unit tests |
| `GSE_BUILD_PLUGINS` | ON | Build C++ plugins |
| `GSE_BUILD_GENERATORS` | ON | Build data generators |
| `GSE_BUILD_GUI` | OFF | Build Qt6 GUI |
| `GSE_BUILD_WEB_BACKEND` | OFF | Build web UI backend |
| `GSE_USE_SEQAN3` | ON | Use SeqAn3 library (auto-download) |
| `GSE_USE_HTSLIB` | OFF | Use HTSlib (system install required) |
| `GSE_USE_SYSTEM_DEPS` | OFF | Prefer system-installed dependencies |
| `GSE_ENABLE_SANITIZERS` | OFF | Enable AddressSanitizer and UBSan |

## Platform-Specific Notes

### Windows (MSVC)

```powershell
# Open Developer Command Prompt for VS 2022
cd d:\work\Projects\GenomicStreamEngine\genomic_stream_engine

# Use preset (recommended)
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release

# Or manually
cmake -B build -G "Visual Studio 17 2022" -A x64 `
    -DCMAKE_BUILD_TYPE=Release `
    -DGSE_BUILD_TESTS=ON

cmake --build build --config Release --parallel
```

**Requirements:**
- Visual Studio 2022 (17.0 or later)
- C++23 features: `/std:c++latest`

### Linux

```bash
# Ubuntu/Debian dependencies
sudo apt-get install g++-13 cmake ninja-build zlib1g-dev

# Build with preset
cmake --preset linux-gcc-release
cmake --build --preset linux-gcc-release

# Run tests
ctest --preset linux-gcc-debug
```

**Requirements:**
- GCC 13+ or Clang 17+
- CMake 3.20+

### macOS

```bash
# Install dependencies
brew install cmake ninja zlib

# Build
brew install gcc  # if needed
cmake --preset macos-clang-release
cmake --build --preset macos-clang-release
```

## Build Outputs

After successful build, you'll find:

```
build/
├── bin/
│   ├── genomic_engine.dll/.so       # Core library
│   ├── seqan_kmer.dll/.so          # Plugins
│   ├── seqan_alignment.dll/.so
│   ├── htslib_coverage.dll/.so
│   ├── vcf_stats.dll/.so
│   └── generator_cli.exe           # Data generators
├── lib/
│   └── *.lib / *.a                 # Static libraries
└── plugins/                        # Plugin directory
```

## Advanced Configuration

### Using vcpkg

```powershell
# Install vcpkg
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat

# Install dependencies
C:\vcpkg\vcpkg install zlib htslib nlohmann-json seqan3

# Configure with vcpkg toolchain
cmake -B build `
    -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake `
    -DGSE_USE_SYSTEM_DEPS=ON
```

### Using Conan

```bash
# Install Conan
pip install conan

# Create profile
conan profile detect --force

# Install dependencies
conan install . --output-folder=build --build=missing

# Configure with Conan toolchain
cmake -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake
```

### Cross-Compilation

```bash
# Example: Build for ARM64 on x86_64 Linux
cmake -B build-arm64 \
    -DCMAKE_TOOLCHAIN_FILE=cmake/arm64-linux-toolchain.cmake \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build-arm64
```

## Troubleshooting

### SeqAn3 not found

If SeqAn3 is not automatically downloaded:

```bash
# Manual download
git clone https://github.com/seqan/seqan3.git third_party/seqan3

# Configure with path
cmake -B build -DSEQAN3_ROOT=third_party/seqan3
```

### zlib not found

```bash
# Ubuntu/Debian
sudo apt-get install zlib1g-dev

# macOS
brew install zlib

# Or disable compression
cmake -B build -DCMAKE_DISABLE_FIND_PACKAGE_ZLIB=TRUE
```

### Qt6 not found

```bash
# Disable GUI build
cmake -B build -DGSE_BUILD_GUI=OFF

# Or install Qt6
cmake -B build -DQT_DIR=/path/to/qt6/lib/cmake/Qt6
```

### Slow FetchContent downloads

If dependency downloads are slow, use shallow clones:

```cmake
set(FETCHCONTENT_QUIET FALSE)
set(FETCHCONTENT_UPDATES_DISCONNECTED TRUE)
```

Or use system packages:

```bash
cmake -B build -DGSE_USE_SYSTEM_DEPS=ON
```

## IDE Integration

### Visual Studio

Open the folder in VS 2022, CMake will configure automatically.
Select a preset from: `Project > CMake Presets`

### CLion

1. Open the project
2. CMake should auto-detect `CMakePresets.json`
3. Select preset from build profiles

### VS Code

Install extensions:
- CMake Tools (Microsoft)
- C/C++ (Microsoft)

Open folder, CMake Tools will detect presets.

## Packaging

```bash
# Create distribution package
cmake --build build --target package

# Creates:
# - genomic-stream-engine-0.1.0-Linux.tar.gz
# - genomic-stream-engine-0.1.0-win64.exe (Windows)
# - genomic-stream-engine-0.1.0-Darwin.dmg (macOS)
```

## Docker Build

```dockerfile
# Dockerfile
FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    build-essential cmake ninja-build \
    zlib1g-dev git

COPY . /src
WORKDIR /src

RUN cmake -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DGSE_BUILD_TESTS=ON && \
    cmake --build build

CMD ["./build/bin/genomic_stream_engine"]
```

Build and run:
```bash
docker build -t genomic-engine .
docker run -it genomic-engine
```
