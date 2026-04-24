# Contributing to GenomicStreamEngine

Thank you for your interest in contributing to GenomicStreamEngine! This document provides guidelines for contributing to the project.

## Code of Conduct

- Be respectful and inclusive
- Provide constructive feedback
- Focus on what is best for the community
- Show empathy towards other community members

## Getting Started

### Prerequisites

- Rust 1.70+ (2021 edition)
- C++23 compatible compiler (GCC 14+, Clang 18+, MSVC 2022)
- CMake 3.20+
- Git

### Setting Up the Development Environment

1. Fork the repository on GitHub
2. Clone your fork:
```bash
git clone https://github.com/yourusername/genomic_stream_engine.git
cd genomic_stream_engine
```

3. Add the upstream repository:
```bash
git remote add upstream https://github.com/original/genomic_stream_engine.git
```

4. Build the project:
```bash
# Windows
build.bat

# Linux/macOS
./build.sh
```

## Development Workflow

### Branching Strategy

- `main` - Stable release branch
- `develop` - Development branch for next release
- `feature/*` - Feature branches
- `bugfix/*` - Bug fix branches
- `hotfix/*` - Critical hotfixes for production

### Creating a Feature Branch

```bash
git checkout develop
git pull upstream develop
git checkout -b feature/your-feature-name
```

### Making Changes

1. Write clear, descriptive commit messages
2. Follow the existing code style
3. Add tests for new functionality
4. Update documentation as needed

#### Commit Message Format

```
type(scope): subject

body

footer
```

Types:
- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation changes
- `style`: Code style changes (formatting, etc.)
- `refactor`: Code refactoring
- `test`: Adding or updating tests
- `chore`: Maintenance tasks

Example:
```
feat(parser): add support for gzipped FASTQ files

Implemented streaming decompression for gzipped FASTQ files
using zlib. This reduces memory usage for large datasets.

Closes #123
```

### Testing

Before submitting a pull request, ensure:

1. All tests pass:
```bash
# C++ tests
cd cpp_tests
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest

# Rust tests
cargo test --test integration_test

# Web UI tests
cd web_ui/backend
cargo test
```

2. Code compiles without warnings:
```bash
cargo build --release
```

3. No linting errors:
```bash
cargo clippy -- -D warnings
```

4. Code is formatted:
```bash
cargo fmt
```

## Submitting Changes

1. Push your changes to your fork:
```bash
git push origin feature/your-feature-name
```

2. Create a pull request on GitHub
3. Fill in the PR template with:
   - Description of changes
   - Related issues
   - Testing performed
   - Screenshots (if applicable for UI changes)

4. Wait for code review
5. Address review feedback
6. Once approved, your changes will be merged

## Coding Standards

### Rust

- Follow Rust API Guidelines
- Use `cargo fmt` for formatting
- Use `cargo clippy` for linting
- Document public APIs with `///` comments
- Write unit tests for all public functions

### C++

- Follow C++ Core Guidelines
- Use Doxygen comments for public APIs
- Prefer RAII for resource management
- Use `std::string_view` for read-only string parameters
- Avoid raw pointers where possible

### Web UI

- Follow modern JavaScript best practices
- Use meaningful variable and function names
- Add comments for complex logic
- Test in multiple browsers (Chrome, Firefox, Safari)

## Documentation

- Update README.md for user-facing changes
- Add Doxygen comments for C++ APIs
- Update API documentation for web endpoints
- Add examples for new features

## Reporting Bugs

When reporting bugs, please include:

- Operating system and version
- Rust and C++ compiler versions
- Steps to reproduce the issue
- Expected behavior
- Actual behavior
- Error messages or stack traces
- Sample data if applicable

## Feature Requests

For feature requests:

- Describe the use case
- Explain why the feature would be beneficial
- Provide examples if possible
- Consider if you can implement it yourself

## Questions

For questions:
- Check existing documentation first
- Search existing issues
- Ask in GitHub Discussions
- Be specific and provide context

## License

By contributing to GenomicStreamEngine, you agree that your contributions will be licensed under the MIT License.

## Recognition

Contributors will be recognized in:
- AUTHORS file
- Release notes
- Project documentation

Thank you for contributing to GenomicStreamEngine!
