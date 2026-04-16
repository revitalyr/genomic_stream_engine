@echo off
echo ========================================
echo GenomicEngine Qt6 GUI Build Script
echo ========================================
echo.

REM Check for CMake
where cmake >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake not found. Please install CMake 3.20+
    exit /b 1
)
echo [OK] CMake found

REM Check for Qt6
echo Checking for Qt6...
if not defined CMAKE_PREFIX_PATH (
    echo [WARNING] CMAKE_PREFIX_PATH not set
    echo Please set CMAKE_PREFIX_PATH to Qt6 installation directory
    echo Example: set CMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2019_64
    echo.
    set /p CMAKE_PREFIX_PATH="Enter Qt6 path: "
)

REM Create build directory
if not exist qt_gui\build mkdir qt_gui\build

cd qt_gui\build
echo Configuring with CMake...
cmake .. -DCMAKE_PREFIX_PATH="%CMAKE_PREFIX_PATH%" -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake configuration failed
    cd ..\..
    exit /b 1
)

echo Building Qt6 GUI...
cmake --build . --config Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Build failed
    cd ..\..
    exit /b 1
)
cd ..\..

echo [OK] Qt6 GUI built successfully
echo.
echo ========================================
echo Build Complete!
echo ========================================
echo.
echo Executable: target\debug\genomic_engine_qt6.exe
echo.
echo To run the application:
echo   target\debug\genomic_engine_qt6.exe
