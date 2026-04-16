# Build script for GenomicEngine Qt6 GUI
$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "GenomicEngine Qt6 GUI Build Script" -ForegroundColor Cyan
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

# Check for Qt6
Write-Host "Checking for Qt6..." -ForegroundColor Yellow
$cmakePrefixPath = $env:CMAKE_PREFIX_PATH
if ([string]::IsNullOrEmpty($cmakePrefixPath)) {
    Write-Host "⚠ CMAKE_PREFIX_PATH not set" -ForegroundColor Yellow
    Write-Host "Please set CMAKE_PREFIX_PATH to Qt6 installation directory" -ForegroundColor Yellow
    Write-Host "Example: `$env:CMAKE_PREFIX_PATH = 'C:\Qt\6.x.x\msvc2019_64'" -ForegroundColor Yellow
    Write-Host ""
    $cmakePrefixPath = Read-Host "Enter Qt6 path"
}

# Create build directory
$buildDir = "qt_gui\build"
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
    Write-Host "Created build directory" -ForegroundColor Green
}

# Configure with CMake
Write-Host ""
Write-Host "Configuring with CMake..." -ForegroundColor Yellow
Push-Location $buildDir
try {
    cmake .. -DCMAKE_PREFIX_PATH="$cmakePrefixPath" -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configuration failed"
    }
    Write-Host "✓ CMake configuration successful" -ForegroundColor Green
} finally {
    Pop-Location
}

# Build with CMake
Write-Host "Building Qt6 GUI..." -ForegroundColor Yellow
Push-Location $buildDir
try {
    cmake --build . --config Release
    if ($LASTEXITCODE -ne 0) {
        throw "CMake build failed"
    }
    Write-Host "✓ Qt6 GUI built successfully" -ForegroundColor Green
} finally {
    Pop-Location
}

# Summary
Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Build Complete!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Executable: target\debug\genomic_engine_qt6.exe" -ForegroundColor White
Write-Host ""
Write-Host "To run the application:" -ForegroundColor Yellow
Write-Host "  target\debug\genomic_engine_qt6.exe" -ForegroundColor White
