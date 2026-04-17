#!/usr/bin/env pwsh
#Requires -Version 7.0

param(
    [switch]$SkipRust = $false,
    [switch]$SkipQt = $false,
    [switch]$SkipPlugins = $false
)

$ErrorActionPreference = "Stop"
$ProjectRoot = "D:\work\Projects\GenomicStreamEngine\genomic_stream_engine"
$PluginsDir = "$ProjectRoot\target\plugins"
$ReleaseDir = "$ProjectRoot\target\release"

function Build-Rust {
    Write-Host "=== Building Rust CLI ===" -ForegroundColor Green
    Set-Location $ProjectRoot
    
    # Build with FFI feature
    cargo build --release --features cpp-ffi
    
    if ($LASTEXITCODE -ne 0) {
        throw "Rust build failed"
    }
    
    Write-Host "✓ Rust build complete" -ForegroundColor Green
}

function Build-Qt {
    Write-Host "=== Building Qt6 GUI ===" -ForegroundColor Green
    Set-Location $ProjectRoot
    
    if (-not (Test-Path "build_win")) {
        cmake -B build_win -G "Visual Studio 17 2022" -DCMAKE_BUILD_TYPE=Release
    }
    
    cmake --build build_win --config Release --parallel
    
    if ($LASTEXITCODE -ne 0) {
        throw "Qt build failed"
    }
    
    Write-Host "✓ Qt build complete" -ForegroundColor Green
}

function Copy-Plugins {
    Write-Host "=== Copying WSL plugins ===" -ForegroundColor Green
    
    if (-not (Test-Path $PluginsDir)) {
        Write-Warning "Plugins directory not found: $PluginsDir"
        Write-Warning "Run ./build_wsl.sh in WSL first!"
        return
    }
    
    if (-not (Test-Path $ReleaseDir)) {
        New-Item -ItemType Directory -Path $ReleaseDir -Force | Out-Null
    }
    
    # Copy all .so files
    $plugins = Get-ChildItem -Path $PluginsDir -Filter "*.so" -Recurse
    
    if ($plugins.Count -eq 0) {
        Write-Warning "No .so plugins found in $PluginsDir"
        return
    }
    
    foreach ($plugin in $plugins) {
        Copy-Item -Path $plugin.FullName -Destination $ReleaseDir -Force
        Write-Host "  Copied: $($plugin.Name)" -ForegroundColor Gray
    }
    
    Write-Host "✓ Copied $($plugins.Count) plugins" -ForegroundColor Green
}

# Main build flow
try {
    if (-not $SkipRust) {
        Build-Rust
    }
    
    if (-not $SkipQt) {
        Build-Qt
    }
    
    if (-not $SkipPlugins) {
        Copy-Plugins
    }
    
    Write-Host ""
    Write-Host "=== Windows build complete ===" -ForegroundColor Cyan
    Write-Host "Run: cargo run --release --features cpp-ffi" -ForegroundColor Yellow
}
catch {
    Write-Error "Build failed: $_"
    exit 1
}
