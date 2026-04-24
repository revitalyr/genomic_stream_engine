# GenomicStreamEngine

A high-performance in-memory genomic data processing engine with a Rust frontend and C++23 plugin backend. Features include FASTQ parsing, k-mer indexing, pattern matching, and a modern web UI for data visualization.

## Features

- **FASTQ Parsing**: Streaming line-by-line parser for standard FASTQ format
- **K-mer Indexing**: Hash-based indexing for O(1) average-case pattern lookup
- **Pattern Matching**: Exact k-mer matching with position tracking
- **Web UI**: Modern browser-based interface with drag-and-drop file upload
- **Data Generation**: Built-in tools for generating synthetic FASTQ, BAM, and VCF data
- **Plugin Architecture**: Extensible C++ plugin system for custom analysis tools
- **Cross-Language FFI**: Seamless integration between Rust and C++ via C FFI

## System Architecture

The system implements a hybrid architecture separating interface from computational core:

- **Frontend (Rust)**: User interface, orchestration, and web server (Axum)
- **Backend (C++23)**: High-performance computational plugins
- **Interface**: C FFI layer enabling cross-language communication
- **Web UI**: HTML/JavaScript frontend with Plotly.js visualization

## Project Structure

```
genomic_stream_engine/
├── Cargo.toml              # Rust project configuration
├── build.rs                # Build script for C++ library linking
├── README.md               # This file
├── LICENSE                 # MIT License
├── CONTRIBUTING.md         # Contribution guidelines
├── src/                    # Rust source code
│   ├── main.rs            # CLI entry point
│   ├── lib.rs             # Library interface
│   └── ffi.rs             # FFI bindings
├── web_ui/                 # Web UI components
│   ├── backend/           # Axum web server
│   │   ├── src/main.rs    # Server implementation
│   │   └── Cargo.toml     # Backend dependencies
│   └── frontend/          # HTML/JS frontend
│       └── index.html     # Web interface
├── cpp_plugins/            # C++ computational plugins
│   ├── CMakeLists.txt     # C++ build configuration
│   ├── include/           # C++ headers
│   │   ├── genomic_data.h
│   │   ├── fastq_parser.h
│   │   ├── kmer_index.h
│   │   ├── genomic_engine.h
│   │   └── ffi_interface.h
│   └── src/               # C++ implementations
│       ├── fastq_parser.cpp
│       ├── kmer_index.cpp
│       ├── genomic_engine.cpp
│       └── ffi_interface.cpp
├── cpp_tests/              # C++ unit tests
├── data_generators/        # C++ data generation tools
└── build/                  # Build output directory
```

## Quick Start

### Prerequisites

- Rust 1.70+ (2021 edition)
- C++23 compatible compiler (GCC 14+, Clang 18+, MSVC 2022)
- CMake 3.20+
- Node.js (for web UI development, optional)

### Installation

1. Clone the repository:
```bash
git clone https://github.com/yourusername/genomic_stream_engine.git
cd genomic_stream_engine
```

2. Build the project:
```bash
# Windows
build.bat

# Linux/macOS
./build.sh
```

Or build manually:
```bash
# Build C++ library
cd cpp_plugins
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# Build Rust CLI
cd ..
cargo build --release --features cpp-ffi

# Build Web UI backend
cd web_ui/backend
cargo build --release
```

### Running the Application

**CLI Mode:**
```bash
cargo run --release --features cpp-ffi -- sample.fastq
```

**Web UI Mode:**
```bash
cd web_ui/backend
cargo run --release
```

Then open http://localhost:3000 in your browser.

## Usage

### CLI Usage

```bash
# Index a FASTQ file and search for patterns
genomic_stream_engine sample.fastq --kmer-size 5 --pattern "ACGT"

# Generate synthetic data
cd data_generators
./generator_cli.exe --type fastq --reads 1000 --length 150
```

### Web UI

1. Start the web server: `cd web_ui/backend && cargo run --release`
2. Open http://localhost:3000
3. Drag and drop FASTQ files to upload
4. Select analysis plugins from the dropdown
5. View results in interactive plots and tables

## API Documentation

### C++ Plugin API

See the header files in `cpp_plugins/include/` for detailed documentation:

- `genomic_data.h`: Core data structures (Read, Match)
- `fastq_parser.h`: FASTQ file parsing
- `kmer_index.h`: K-mer indexing and pattern matching
- `genomic_engine.h`: Main processing engine
- `ffi_interface.h`: C FFI bindings

### Web API

The web server exposes the following REST endpoints:

- `GET /health` - Health check
- `GET /api/plugins` - List available plugins
- `POST /api/upload` - Upload file for processing
- `POST /api/generate/fastq` - Generate FASTQ data
- `POST /api/generate/bam` - Generate BAM data
- `POST /api/generate/vcf` - Generate VCF data
- `POST /api/process/kmer` - K-mer analysis
- `POST /api/process/coverage` - Coverage analysis
- `POST /api/process/alignment` - Alignment analysis
- `POST /api/process/variants` - Variant calling
- `GET /api/jobs/:id` - Get job status

## Performance

| Operation | Time Complexity | Space Complexity |
|-----------|----------------|-------------------|
| FASTQ parsing | O(n) | O(m) |
| K-mer indexing | O(m) | O(m) |
| Pattern lookup | O(1) avg, O(n) worst | O(1) |
| Index construction | O(m) | O(m) |

Where n = file size, m = total sequence length

## Testing

```bash
# C++ unit tests
cd cpp_tests
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest

# Rust integration tests
cargo test --test integration_test

# Web UI tests
cd web_ui/backend
cargo test
```

## Contributing

Contributions are welcome! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- Built with Rust, C++23, and Axum
- Visualization powered by Plotly.js
- Inspired by modern bioinformatics tools like BWA, Bowtie, and SAMtools

## Future Work

- [ ] SIMD-accelerated pattern matching using AVX2
- [ ] Parallel indexing with `std::execution::par`
- [ ] Support for approximate matching
- [ ] BAM/VCF format support
- [ ] Bloom filter for negative lookups
- [ ] Real-time streaming analysis
- [ ] Docker containerization
- [ ] Cloud deployment options
