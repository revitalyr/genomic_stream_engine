# Genomic Stream Engine - Extended Demo

A comprehensive demonstration project for high-performance genomic data processing using Rust frontend, C++23 backend, plugin system, Qt6 GUI, and Web API.

## Architecture

```
genomic_stream_engine/
├── src/                    # Rust frontend (CLI + Web API)
├── cpp_plugins/            # C++23 plugins
│   ├── seqan_kmer/        # K-mer indexing with SeqAn3
│   ├── seqan_alignment/   # Smith-Waterman alignment
│   ├── htslib_coverage/   # BAM coverage analysis
│   └── vcf_stats/         # Variant statistics
├── data_generators/       # Synthetic data generation
├── qt_gui/                # Qt6 GUI with visualizations
├── web_ui/                # Web interface (Rust + TypeScript)
└── docs/                  # Documentation
```

## Features

### 🔌 Plugin System
- **Hot-loading**: Load/unload plugins at runtime
- **C ABI interface**: Cross-language compatibility
- **JSON manifests**: Self-describing plugins
- **4 built-in plugins**:
  - `seqan_kmer`: FASTQ/FASTA k-mer indexing with minimizers
  - `seqan_alignment`: Smith-Waterman and Needleman-Wunsch alignment
  - `htslib_coverage`: BAM/SAM coverage analysis with GC-bias
  - `vcf_stats`: VCF variant statistics (Ti/Tv, allele frequencies)

### 📊 Data Generators
- **FASTQ**: Random sequences with GC bias, errors, quality scores
- **BAM/SAM**: Synthetic alignments with CIGAR, MAPQ, flags
- **VCF**: SNPs, indels with Ti/Tv ratio control

### 🖥️ Qt6 GUI
- **Drag & drop** file loading
- **Tabbed interface**: Processing, Visualization, Plugins
- **Charts**: Histograms, coverage plots, variant tables (QtCharts)
- **Plugin browser**: List and run plugins

### 🌐 Web Interface
- **Backend**: Axum-based Rust server
- **Frontend**: HTML5 + Plotly.js + Tabulator
- **REST API**: Upload, generate, process endpoints
- **WebSocket**: Real-time progress updates

## Building

### Prerequisites
- Rust 1.75+ with Cargo
- C++23 compiler (MSVC 2022, GCC 13, Clang 17)
- CMake 3.20+
- Qt6 (for GUI)
- SeqAn3, HTSlib (optional, for full functionality)

### Windows (MSVC)

```powershell
# Build Rust components
cargo build --release

# Build C++ plugins
mkdir cpp_plugins\build
cd cpp_plugins\build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release

# Build data generators
cd ..\..\data_generators
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release

# Build Qt GUI
cd ..\..\qt_gui
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:\Qt\6.6.0\msvc2019_64
cmake --build . --config Release
```

### Linux/macOS

```bash
# Build everything
./build.sh

# Or manually:
cargo build --release

cd cpp_plugins && mkdir build && cd build
cmake .. && make -j$(nproc)

cd ../../data_generators && mkdir build && cd build
cmake .. && make -j$(nproc)

cd ../../qt_gui && mkdir build && cd build
cmake .. -DQT_DIR=/path/to/qt6 && make -j$(nproc)
```

## Usage

### CLI

```bash
# Query k-mer index
genomic-stream-engine query -i sample.fastq ACTGT

# Generate test data
genomic-stream-engine generate fastq -o output.fastq -n 1000 -l 150
genomic-stream-engine generate bam -o output.sam -n 10000
genomic-stream-engine generate vcf -o output.vcf -n 10000 --titv 2.0

# List plugins
genomic-stream-engine plugins -v

# Run specific plugin
genomic-stream-engine run seqan_kmer -i reads.fastq -k 31
genomic-stream-engine run htslib_coverage -i alignments.bam
genomic-stream-engine run vcf_stats -i variants.vcf

# Auto-detect file type and process
genomic-stream-engine process sample.fastq

# Start web server
genomic-stream-engine web -p 3000

# Launch Qt GUI
genomic-stream-engine gui
```

### Web API

Start the backend:
```bash
cd web_ui/backend
cargo run
```

Open `http://localhost:3000` in browser.

#### API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/health` | GET | Health check |
| `/api/plugins` | GET | List plugins |
| `/api/upload` | POST | Upload file |
| `/api/generate/fastq` | POST | Generate FASTQ |
| `/api/generate/bam` | POST | Generate BAM |
| `/api/generate/vcf` | POST | Generate VCF |
| `/api/process/kmer` | POST | K-mer processing |
| `/api/process/coverage` | POST | Coverage analysis |
| `/api/process/alignment` | POST | Sequence alignment |
| `/api/process/variants` | POST | Variant statistics |
| `/api/jobs/:id` | GET | Job status |

#### Example API Requests

```bash
# Upload file
curl -X POST -F "file=@sample.fastq" http://localhost:3000/api/upload

# Generate data
curl -X POST http://localhost:3000/api/generate/fastq \
  -H "Content-Type: application/json" \
  -d '{"type":"fastq","count":1000,"length":150}'

# Process with plugin
curl -X POST http://localhost:3000/api/process/kmer \
  -H "Content-Type: application/json" \
  -d '{"plugin":"seqan_kmer","options":{"file":"uploaded.fastq","k":31}}'
```

### Qt6 GUI

```bash
./qt_gui/build/qt_gui
```

Features:
- **Drag & drop** files into the window
- **Plugin selector** to choose processing method
- **Visualization tab** with Plotly-style charts
- **Progress bar** for long operations

## Plugin Development

### C++ Plugin Template

```cpp
#include "plugin_api.h"

extern "C" {

GENOMIC_PLUGIN_API const PluginInfo* plugin_info() {
    static PluginInfo info = {
        GENOMIC_PLUGIN_API_VERSION,
        "my_plugin",
        "1.0.0",
        "My custom plugin",
        "Author",
        PluginCapability::FastqInput | PluginCapability::JsonExport,
        15, 63
    };
    return &info;
}

GENOMIC_PLUGIN_API PluginHandle plugin_create() {
    return new MyPluginInstance();
}

GENOMIC_PLUGIN_API void plugin_destroy(PluginHandle handle) {
    delete static_cast<MyPluginInstance*>(handle);
}

GENOMIC_PLUGIN_API ProcessResult plugin_process(
    PluginHandle handle, 
    const InputData* input
) {
    // Process input and return result
}

GENOMIC_PLUGIN_API void plugin_free_result(ProcessResult* result) {
    // Clean up allocated memory
}

} // extern "C"
```

### Build Plugin

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_plugin LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)

add_library(my_plugin SHARED src/plugin.cpp)
target_include_directories(my_plugin PRIVATE 
    ${CMAKE_SOURCE_DIR}/cpp_plugins/include)

# Install to plugins directory
install(TARGETS my_plugin DESTINATION plugins)
```

## Testing

```bash
# Run Rust tests
cargo test

# Run C++ tests (GoogleTest)
cd cpp_tests && mkdir build && cd build
cmake .. && cmake --build . && ctest

# Integration tests
python tests/integration/test_api.py
```

## Project Structure Overview

```
genomic_stream_engine/
├── src/                          # Rust source code
│   ├── main.rs                   # Original CLI entry point
│   ├── main_extended.rs          # Extended CLI with subcommands
│   ├── generate.rs               # Data generation module
│   ├── plugin_cli.rs             # Plugin CLI utilities
│   ├── ffi.rs                    # FFI bindings to C++
│   └── lib.rs                    # Library exports
│
├── cpp_plugins/                  # C++ plugin system
│   ├── include/
│   │   ├── plugin_api.h          # Plugin C ABI interface
│   │   └── plugin_registry.h     # Plugin registry & hot-loading
│   ├── src/
│   │   └── plugin_registry.cpp   # Registry implementation
│   ├── seqan_kmer/               # K-mer plugin
│   │   ├── CMakeLists.txt
│   │   ├── include/kmer_index.h
│   │   └── src/
│   │       ├── seqan_kmer_plugin.cpp
│   │       ├── kmer_index.cpp
│   │       └── minimizer_index.cpp
│   ├── seqan_alignment/          # Alignment plugin
│   │   └── src/alignment_plugin.cpp
│   ├── htslib_coverage/          # Coverage plugin
│   │   └── src/coverage_plugin.cpp
│   └── vcf_stats/                # VCF statistics plugin
│       └── src/vcf_stats_plugin.cpp
│
├── data_generators/              # Synthetic data generation
│   ├── CMakeLists.txt
│   ├── include/
│   │   ├── fastq_generator.h
│   │   ├── bam_generator.h
│   │   └── vcf_generator.h
│   └── src/
│       ├── main.cpp              # CLI for generators
│       ├── fastq_generator.cpp
│       ├── bam_generator.cpp
│       └── vcf_generator.cpp
│
├── qt_gui/                       # Qt6 GUI
│   ├── CMakeLists.txt
│   ├── MainWindow.h/cpp          # Original window
│   ├── MainWindowExtended.h/cpp  # Extended with plugins/charts
│   └── main.cpp
│
├── web_ui/                       # Web interface
│   ├── backend/
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── main.rs           # Axum server
│   │       └── plugin_api.rs     # Plugin FFI
│   └── frontend/
│       └── index.html            # Plotly.js frontend
│
├── docs/                         # Documentation
│   ├── index.html
│   └── README.md
│
├── Cargo.toml                    # Rust project config
├── CMakeLists.txt                # Root CMake (if used)
├── build.bat                     # Windows build script
├── build.ps1                     # PowerShell build script
└── README_EXTENDED.md            # This file
```

## Performance

Benchmarks on AMD Ryzen 9 5900X:

| Operation | Throughput |
|-----------|------------|
| FASTQ parsing | ~1M reads/sec |
| k-mer indexing (k=31) | ~500K kmers/sec |
| Smith-Waterman (150x150) | ~10K alignments/sec |
| BAM coverage (30x WGS) | ~50MB/sec |

## License

MIT License - See LICENSE file for details.

## Contributing

Contributions welcome! Please see CONTRIBUTING.md for guidelines.

## References

- SeqAn3: https://docs.seqan.de/seqan/3-master-user/
- HTSlib: https://www.htslib.org/
- Qt6: https://doc.qt.io/qt-6/
- Axum: https://docs.rs/axum/
