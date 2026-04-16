@echo off
echo ========================================
echo GenomicEngine C++ Tests Build Script
echo ========================================
echo.

REM Check for CMake
where cmake >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not found. Please install CMake 3.20+
    exit /b 1
)
echo [OK] CMake found

REM Create build directory
if not exist cpp_tests\build mkdir cpp_tests\build

cd cpp_tests\build
echo Configuring with CMake...
cmake .. -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake configuration failed
    cd ..\..
    exit /b 1
)

echo Building C++ tests...
cmake --build . --config Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Build failed
    cd ..\..
    exit /b 1
)

echo.
echo Running C++ tests...
cmake --build . --config Release --target test
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Tests failed
    cd ..\..
    exit /b 1
)

cd ..\..
echo [OK] C++ tests completed successfully
echo.
echo ========================================
echo Tests Complete!
echo ========================================
