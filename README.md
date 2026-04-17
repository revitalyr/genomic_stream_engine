# GenomicStreamEngine

In-memory genomic data processing engine with Rust frontend and C++23 plugin backend.

## System Architecture

The system implements a hybrid architecture separating interface from computational core:

- **Frontend (Rust)**: User interface and orchestration layer
- **Backend (C++23)**: High-performance computational plugins
- **Interface**: C FFI layer enabling cross-language communication

## Core Functionality

### FASTQ Parsing

The FASTQ parser implements a streaming line-by-line parser with the following characteristics:

- **Input format**: Standard FASTQ with four-line records (identifier, sequence, separator, quality)
- **Data structures**: `Read` struct containing `id` (string), `sequence` (string), `quality` (string)
- **Error handling**: Exception-based error propagation for file I/O failures
- **Memory management**: Uses `std::string` for dynamic allocation; no pre-allocation strategy implemented

### K-mer Indexing

The k-mer index implements a hash-based indexing structure:

- **K-mer definition**: Substrings of fixed length k (configurable, typically k=5..15)
- **Data structure**: `std::unordered_map<std::string, std::vector<Match>>` mapping k-mers to match positions
- **Match representation**: `Match` struct containing `read_id` (uint64_t) and `position` (uint64_t)
- **Indexing algorithm**: For each read, extract all k-mers by sliding window, store position for each occurrence
- **Performance characteristics**:
  - Average lookup: O(1) hash table access
  - Memory: Pre-reserves hash map buckets to reduce relocations
  - Worst-case lookup: O(n) due to hash collisions
- **Limitations**: No collision handling beyond std::unordered_map default behavior

### Pattern Search

The search API provides exact pattern matching:

- **Algorithm**: Direct hash table lookup using query pattern as key
- **Return value**: Pointer to vector of Match structures, nullptr if no matches
- **Memory ownership**: Caller responsible for not modifying returned data; lifetime tied to index
- **Complexity**: O(1) average case, O(n) worst case

## Implementation Details

### C++23 Features

- **std::string_view**: Used for zero-copy string operations where applicable
- **RAII**: Resource management through destructors (GenomicEngine, KmerIndex, FastqParser)
- **SIMD infrastructure**: Headers included (`<immintrin.h>`) but implementation placeholder only
- **Parallel execution**: Headers included (`<execution>`) but not utilized in current implementation

### Performance Optimizations

- **Hash map pre-allocation**: Buckets reserved during construction to minimize relocations
- **Cache locality**: Data structures organized for sequential access patterns
- **Memory allocation**: No allocations in hot path for index construction; allocation occurs during read parsing

### FFI Interface

The C FFI layer provides compatibility between Rust and C++:

- **Opaque pointers**: `void*` handles for C++ objects (GenomicEngineHandle, MatchArrayHandle)
- **Calling convention**: `extern "C"` for C-compatible linkage
- **Platform-specific**: Windows DLL export/import macros for proper symbol visibility
- **Memory management**: Manual destruction through explicit function calls (genomic_engine_destroy, genomic_engine_free_matches)

## Project Structure

```
genomic_stream_engine/
├── Cargo.toml              # Rust project configuration with feature flags
├── build.rs                # Build script for C++ library linking
├── sample.fastq            # Test data
├── src/
│   ├── main.rs            # Rust CLI frontend
│   ├── lib.rs             # Library crate interface
│   └── ffi.rs             # FFI bindings and safe wrappers
├── tests/
│   └── integration_test.rs # Rust integration tests
├── cpp_plugins/
│   ├── CMakeLists.txt     # C++ build configuration
│   ├── include/           # C++ headers
│   │   ├── genomic_data.h       # Data structures
│   │   ├── fastq_parser.h       # FASTQ parser interface
│   │   ├── kmer_index.h         # K-mer index interface
│   │   ├── genomic_engine.h     # Engine interface
│   │   └── ffi_interface.h      # C FFI interface
│   └── src/               # C++ implementations
│       ├── fastq_parser.cpp
│       ├── kmer_index.cpp
│       ├── genomic_engine.cpp
│       └── ffi_interface.cpp
├── cpp_tests/
│   ├── CMakeLists.txt     # C++ test configuration
│   ├── test_fastq_parser.cpp
│   ├── test_kmer_index.cpp
│   └── test_genomic_engine.cpp
└── qt_gui/
    ├── CMakeLists.txt     # Qt6 GUI build configuration
    ├── main.cpp
    ├── MainWindow.h
    └── MainWindow.cpp
```

## Quick Start

### Build and Run Rust CLI Demo

```cmd
build.bat
```

Or manually:
```bash
# Build C++ library first
cd cpp_plugins
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# Build Rust demo
cd ..
cargo build --release --features cpp-ffi
cargo run --release --features cpp-ffi
```

### Build and Run Qt6 GUI

**Important**: Ensure Qt6 is installed at `D:\work\Qt\6.7.0\msvc2019_64` and added to PATH.

```cmd
cd qt_gui
cmake -B build -DQt6_DIR="D:\work\Qt\6.7.0\msvc2019_64\lib\cmake\Qt6" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

**Hints for Qt GUI:**
- Use Release build configuration to avoid debug/release DLL mismatch issues
- Qt debug DLLs have 'd' suffix (e.g., Qt6Cored.dll), release DLLs do not
- Ensure `Qt6_DIR` points to the correct Qt installation (not vcpkg)
- Copy required Qt DLLs to the executable directory:
  - Qt6Core.dll, Qt6Gui.dll, Qt6Widgets.dll
  - All other Qt6*.dll from Qt bin directory
  - Platform plugins from Qt plugins/platforms to a `platforms` subdirectory
- Copy `genomic_engine.dll` from `cpp_plugins/build/build` to executable directory
- Copy `sample.fastq` to executable directory for testing

**Common Issues:**
- **Exit code 1 with no output**: Usually indicates Qt DLL mismatch or missing dependencies
- **"Engine is not initialized"**: Check that GenomicEngine constructor is not commented out
- **DLL loading errors**: Verify all Qt DLLs and platform plugins are present and match the build type

## Build System

### Prerequisites

- Rust 2021 edition
- C++23 compatible compiler (GCC 14+, Clang 18+, MSVC 2022)
- CMake 3.20+
- Qt6 (for GUI demo only)

### Qt6 Installation

Qt6 can be installed using the aqtinstall tool:

```bash
pip install aqtinstall
aqt list-qt windows desktop --arch 6.7.0
aqt install-qt windows desktop 6.7.0 win64_msvc2019_64 -O <installation_path>
```

For example, to install to `D:\work\Qt`:
```bash
aqt install-qt windows desktop 6.7.0 win64_msvc2019_64 -O D:\work\Qt
```

After installation, add the Qt bin directory to PATH:
```cmd
set PATH=%PATH%;D:\work\Qt\6.7.0\msvc2019_64\bin
```

Or in PowerShell:
```powershell
$env:PATH += ";D:\work\Qt\6.7.0\msvc2019_64\bin"
```

### Build Process

**Automated build (Windows):**
```cmd
build.bat
```

**Manual build:**
```bash
cargo build --bin genomic_stream_engine --features cpp-ffi
```

The build process:
1. Compiles C++ plugins to shared library (DLL on Windows)
2. Links Rust binary with C++ library via FFI
3. Requires manual DLL placement in target directory for runtime

**C++ unit tests:**
```cmd
build_cpp_tests.bat
```

**Rust integration tests:**
```bash
cargo test --test integration_test
```

## Algorithmic Complexity

| Operation | Time Complexity | Space Complexity |
|-----------|----------------|-------------------|
| FASTQ parsing | O(n) where n is file size | O(m) where m is total read length |
| K-mer indexing | O(m) where m is total read length | O(m) for all k-mers |
| Pattern lookup | O(1) average, O(n) worst case | O(1) for result reference |
| Index construction | O(m) | O(m) |

## Known Limitations

- No SIMD implementation for pattern matching (infrastructure present, not utilized)
- No parallel execution for indexing or searching
- Hash-based index susceptible to collision attacks
- No support for approximate matching or errors
- Limited to exact k-mer matching only
- Memory consumption scales linearly with total sequence length

## Testing

**Unit tests (C++):**
- FASTQ parser: File opening, read extraction, EOF handling
- K-mer index: Construction, lookup, edge cases
- Genomic engine: Integration of parser and index

**Integration tests (Rust):**
- Project structure validation
- File existence verification
- Sample data integrity

## Future Work

- SIMD-accelerated pattern matching using AVX2 intrinsics
- Parallel indexing using `std::execution::par`
- Custom allocator for k-mer storage
- Support for BAM/VCF formats
- Approximate matching algorithms
- Bloom filter for negative lookups
