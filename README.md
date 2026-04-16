# GenomicStreamEngine

High-performance in-memory genomic data processing engine with Rust frontend and C++23 plugins.

## Architecture

This project uses a hybrid architecture:
- **Rust Frontend**: Provides a modern, safe interface for users
- **C++23 Plugins**: High-performance implementations for genomic data processing

## Features

- **FASTQ Parser**: Efficient parsing of genomic sequence data
- **K-mer Index**: Fast indexing using k-mers (configurable size)
- **Search API**: Ultra-fast pattern matching
- **Performance Optimizations**:
  - SIMD support (AVX2 ready)
  - Pre-allocated buffers
  - Cache-friendly data structures
  - Minimal allocations in hot path

## Project Structure

```
genomic_stream_engine/
├── Cargo.toml              # Rust project configuration
├── build.rs                # Build script for C++ compilation
├── sample.fastq            # Sample FASTQ file for testing
├── src/
│   ├── main.rs            # Rust frontend
│   └── ffi.rs             # FFI bindings to C++
└── cpp_plugins/
    ├── CMakeLists.txt     # C++ build configuration
    ├── include/           # C++ headers
    │   ├── genomic_data.h
    │   ├── fastq_parser.h
    │   ├── kmer_index.h
    │   ├── genomic_engine.h
    │   └── ffi_interface.h
    └── src/               # C++ implementations
        ├── fastq_parser.cpp
        ├── kmer_index.cpp
        ├── genomic_engine.cpp
        └── ffi_interface.cpp
```

## Building

### Prerequisites

- Rust (2021 edition)
- C++23 compatible compiler (GCC 14+, Clang 18+, MSVC 2022)
- CMake 3.20+
- cmake crate for Rust

### Build Scripts

Two build scripts are provided for convenience:

**Windows Batch (recommended):**
```cmd
build.bat
```

**Windows PowerShell:**
```powershell
.\build.ps1
```

If PowerShell blocks script execution, run:
```powershell
Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
```

### Manual Build Steps

```bash
cd genomic_stream_engine
cargo build
```

This will:
1. Compile the C++ plugins using CMake
2. Link the compiled library with the Rust binary
3. Build the Rust frontend

## Running

### Rust Frontend

```bash
cargo run
```

### Qt6 GUI Demo

Two build scripts are provided for the Qt6 GUI:

**Windows Batch:**
```cmd
build_qt_gui.bat
```

**Windows PowerShell:**
```powershell
.\build_qt_gui.ps1
```

**Note:** You need to set `CMAKE_PREFIX_PATH` to your Qt6 installation directory:
```cmd
set CMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2019_64
```

Or in PowerShell:
```powershell
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.x.x\msvc2019_64"
```

**Manual Build:**
```bash
cd qt_gui
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2019_64"
cmake --build . --config Release
```

**Run Qt6 GUI:**
```bash
target\debug\genomic_engine_qt6.exe
```

The program will:
1. Create a genomic engine with k-mer size 5
2. Load the sample FASTQ file
3. Display statistics (read count, index size)
4. Perform sample queries

## Example Output

```
🧬 GenomicStreamEngine - High-performance genomic data processing
================================================================

✓ Engine created successfully with k=5

📂 Loading FASTQ file: sample.fastq
✓ FASTQ file loaded successfully

📊 Statistics:
  Reads loaded: 5
  Index size: 21

🔍 Performing queries:
  Pattern 'ACTGT': 2 matches found
    - Read #0 at position 0
    - Read #2 at position 0
  Pattern 'TTTAA': 2 matches found
    - Read #1 at position 0
    - Read #3 at position 0
  Pattern 'ACGAT': 2 matches found
    - Read #0 at position 5
    - Read #4 at position 0

✓ Processing complete
```

## C++23 Features Used

- `std::string_view` for zero-copy string operations
- Modern RAII patterns
- SIMD intrinsics (`#include <immintrin.h>`)
- Parallel execution support (`#include <execution>`)
- Pre-allocation strategies for performance

## Performance Considerations

- **K-mer Index**: Uses `unordered_map` for O(1) average lookup
- **Memory**: Pre-reserves buckets to minimize reallocations
- **SIMD**: Infrastructure in place for AVX2 acceleration
- **Zero-copy**: Uses `string_view` where possible to avoid allocations

## Future Enhancements

- Full AVX2 SIMD implementation for pattern matching
- Parallel indexing using `std::execution::par`
- Memory pool/arena allocator for k-mers
- BAM/VCF format support
- Distributed execution capabilities

## License

This is a demonstration project for high-performance genomic data processing.
