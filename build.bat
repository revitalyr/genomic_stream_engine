@echo off
echo ========================================
echo GenomicStreamEngine Build Script
echo ========================================
echo.

REM Check for CMake
where cmake >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not found. Please install CMake 3.20+
    exit /b 1
)
echo [OK] CMake found

REM Check for Cargo
where cargo >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Cargo not found. Please install Rust
    exit /b 1
)
echo [OK] Cargo found
echo.

REM Build C++ plugins
echo ----------------------------------------
echo Building C++ Plugins
echo ----------------------------------------

if not exist cpp_plugins\build mkdir cpp_plugins\build

cd cpp_plugins\build
echo Configuring with CMake...
cmake .. -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake configuration failed
    cd ..\..
    exit /b 1
)

echo Building C++ plugins...
cmake --build . --config Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake build failed
    cd ..\..
    exit /b 1
)
cd ..\..
echo [OK] C++ plugins built successfully
echo.

REM Build Rust project
echo ----------------------------------------
echo Building Rust Frontend
echo ----------------------------------------

echo Building with Cargo...
cargo build --release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Cargo build failed
    exit /b 1
)
echo [OK] Rust frontend built successfully
echo.

echo ========================================
echo Build Complete!
echo ========================================
echo.
echo C++ Plugin: cpp_plugins\build\Release\genomic_engine.dll
echo Rust Binary: target\release\genomic_stream_engine.exe
echo.
echo To run the application:
echo   cargo run --release
