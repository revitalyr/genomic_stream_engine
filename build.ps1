# Build script for GenomicStreamEngine
# Builds C++ plugins and Rust frontend

$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "GenomicStreamEngine Build Script" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Check if CMake is available
Write-Host "Checking for CMake..." -ForegroundColor Yellow
try {
    $cmakeVersion = cmake --version
    Write-Host "✓ CMake found: $cmakeVersion" -ForegroundColor Green
} catch {
    Write-Host "✗ CMake not found. Please install CMake 3.20+" -ForegroundColor Red
    exit 1
}

# Check if Rust/Cargo is available
Write-Host "Checking for Cargo..." -ForegroundColor Yellow
try {
    $cargoVersion = cargo --version
    Write-Host "✓ Cargo found: $cargoVersion" -ForegroundColor Green
} catch {
    Write-Host "✗ Cargo not found. Please install Rust" -ForegroundColor Red
    exit 1
}

# Build C++ plugins
Write-Host ""
Write-Host "----------------------------------------" -ForegroundColor Cyan
Write-Host "Building C++ Plugins" -ForegroundColor Cyan
Write-Host "----------------------------------------" -ForegroundColor Cyan

$cppPluginsDir = "cpp_plugins"
$buildDir = "cpp_plugins\build"

# Create build directory
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
    Write-Host "Created build directory" -ForegroundColor Green
}

# Configure with CMake
Write-Host "Configuring with CMake..." -ForegroundColor Yellow
Push-Location $buildDir
try {
    cmake .. -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configuration failed"
    }
    Write-Host "✓ CMake configuration successful" -ForegroundColor Green
} finally {
    Pop-Location
}

# Build with CMake
Write-Host "Building C++ plugins..." -ForegroundColor Yellow
Push-Location $buildDir
try {
    cmake --build . --config Release
    if ($LASTEXITCODE -ne 0) {
        throw "CMake build failed"
    }
    Write-Host "✓ C++ plugins built successfully" -ForegroundColor Green
} finally {
    Pop-Location
}

# Build Rust project
Write-Host ""
Write-Host "----------------------------------------" -ForegroundColor Cyan
Write-Host "Building Rust Frontend" -ForegroundColor Cyan
Write-Host "----------------------------------------" -ForegroundColor Cyan

Write-Host "Building with Cargo..." -ForegroundColor Yellow
try {
    cargo build --release
    if ($LASTEXITCODE -ne 0) {
        throw "Cargo build failed"
    }
    Write-Host "✓ Rust frontend built successfully" -ForegroundColor Green
} catch {
    Write-Host "✗ Cargo build failed" -ForegroundColor Red
    exit 1
}

# Summary
Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Build Complete!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "C++ Plugin: cpp_plugins\build\Release\genomic_engine.dll" -ForegroundColor White
Write-Host "Rust Binary: target\release\genomic_stream_engine.exe" -ForegroundColor White
Write-Host ""
Write-Host "To run the application:" -ForegroundColor Yellow
Write-Host "  cargo run --release" -ForegroundColor White
