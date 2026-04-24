cmake_minimum_required(VERSION 3.20)

project(genomic_stream_engine VERSION 0.1.0 LANGUAGES CXX)

# ============================================================================
# Platform Detection (Windows vs WSL)
# ============================================================================
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(BUILD_ON_WINDOWS TRUE)
    set(BUILD_ON_WSL FALSE)
    message(STATUS "Platform: Windows (MSVC)")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Detect WSL specifically
    if(EXISTS "/proc/sys/fs/binfmt_misc/WSLInterop" OR EXISTS "/mnt/c/Windows")
        set(BUILD_ON_WINDOWS FALSE)
        set(BUILD_ON_WSL TRUE)
        message(STATUS "Platform: WSL (Linux subsystem)")
    else()
        set(BUILD_ON_WINDOWS FALSE)
        set(BUILD_ON_WSL FALSE)
        message(STATUS "Platform: Native Linux")
    endif()
endif()

message(STATUS "CMAKE_SYSTEM_NAME = ${CMAKE_SYSTEM_NAME}")
message(STATUS "BUILD_ON_WINDOWS = ${BUILD_ON_WINDOWS}")
message(STATUS "BUILD_ON_WSL = ${BUILD_ON_WSL}")

# ============================================================================
# C++20 modules are now enabled on all platforms
# ============================================================================
# Essential for SeqAn3 FetchContent success on Windows
set(SEQAN3_DISABLE_COMPILER_CHECK ON CACHE BOOL "Disable SeqAn3 compiler check")
set(SEQAN3_BUILD_TESTS OFF CACHE BOOL "Disable SeqAn3 internal tests")
set(SEQAN3_BUILD_EXAMPLES OFF CACHE BOOL "Disable SeqAn3 internal examples")
set(SEQAN3_VERBOSE_CONFIG OFF CACHE BOOL "Minimize SeqAn3 config output")

# ============================================================================
# Clean up flags based on platform using target properties
# ============================================================================
if(BUILD_ON_WSL)
    message(STATUS "WSL detected — using GCC/Clang flags")
    # C++ standard will be set uniformly below
elseif(BUILD_ON_WINDOWS)
    message(STATUS "Windows detected — using MSVC/clang-cl flags")
    # C++ standard will be set uniformly below
endif()

# ============================================================================
# CMake Options
# ============================================================================
option(GSE_BUILD_TESTS "Build tests" ON)
option(GSE_BUILD_PLUGINS "Build C++ plugins" ON)
option(GSE_BUILD_GENERATORS "Build data generators" ON)
option(GSE_BUILD_GUI "Build Qt6 GUI" OFF)
option(GSE_BUILD_WEB_BACKEND "Build web UI backend" OFF)
option(GSE_USE_SEQAN3 "Use SeqAn3 library (auto-download if not found)" ON)
option(GSE_USE_HTSLIB "Use HTSlib for BAM/VCF (requires system install)" OFF)
option(GSE_USE_SYSTEM_DEPS "Prefer system-installed dependencies" OFF)
option(BUILD_PLUGINS_ONLY "Build only C++ plugins (for WSL cross-compilation)" OFF)

# ============================================================================
# C++ Standard & Global Compiler Config
# ============================================================================
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ensure internal checks (try_compile) use the correct standard and runtime
if(MSVC)
    set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CMAKE_CXX_STANDARD)
    cmake_policy(SET CMP0091 NEW) # Use MSVC_RUNTIME_LIBRARY property
endif()

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Detect clang-cl (Clang on Windows)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND MSVC)
    message(STATUS "Using clang-cl for C++23 support")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Xclang -fcxx-exceptions")
    add_compile_options(/W4)
    add_compile_options(/std:c++latest)

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
elseif(MSVC)
    # Essential flags for SeqAn3 and modern C++ on MSVC
    add_compile_options(/W4 /permissive- /Zc:__cplusplus /utf-8)
    
    # Disable specific warnings for C++23 features
    add_compile_options(/wd5054)  # Deprecated bitwise operations
    add_compile_options(/wd5204)  # Class with virtual functions but no virtual destructor

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2 /GL)
        add_link_options(/LTCG)
    endif()
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    add_compile_options(-Wno-unused-parameter -Wno-unused-variable)

    # Sanitizers for Debug builds
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        option(GSE_ENABLE_SANITIZERS "Enable address and UB sanitizers" OFF)
        if(GSE_ENABLE_SANITIZERS)
            add_compile_options(-fsanitize=address,undefined)
            add_link_options(-fsanitize=address,undefined)
        endif()
    endif()
endif()

# ============================================================================
# Link Time Optimization (LTO) for Release builds
# ============================================================================
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
    message(STATUS "Link Time Optimization (LTO) enabled for Release builds")
endif()

# ============================================================================
# Load FetchContent helpers
# ============================================================================
include(cmake/FetchDependencies.cmake)

# ============================================================================
# Dependencies - SeqAn3 (optional but recommended)
# ============================================================================
if(GSE_USE_SEQAN3)
    fetch_seqan3()
endif()

# ============================================================================
# Dependencies - nlohmann/json (required)
# ============================================================================
fetch_nlohmann_json()

# ============================================================================
# Dependencies - Catch2 v3 (for tests)
# ============================================================================
if(GSE_BUILD_TESTS)
    fetch_catch2()
    enable_testing()
    # Include Catch2 extras for catch_discover_tests
    list(APPEND CMAKE_MODULE_PATH ${Catch2_SOURCE_DIR}/extras)
endif()

# ============================================================================
# Dependencies - zlib (for compression)
# ============================================================================
find_package(ZLIB QUIET)
if(NOT ZLIB_FOUND)
    message(STATUS "ZLIB not found - compression features will be limited")
endif()

# ============================================================================
# Dependencies - HTSlib (optional)
# ============================================================================
if(GSE_USE_HTSLIB)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(HTSLIB htslib)
    endif()
    if(NOT HTSLIB_FOUND)
        message(WARNING "HTSlib not found - BAM/CRAM support disabled")
        set(GSE_USE_HTSLIB OFF)
    endif()
endif()

# ============================================================================
# Dependencies - Qt6 (for GUI)
# ============================================================================
if(GSE_BUILD_GUI)
    find_package(Qt6 COMPONENTS Core Widgets QUIET)
    if(Qt6_FOUND)
        find_package(Qt6 COMPONENTS Charts QUIET)
        if(Qt6Charts_FOUND)
            message(STATUS "Qt6 Charts found - visualization enabled")
        else()
            message(WARNING "Qt6 Charts not found - charts disabled")
        endif()
    else()
        find_package(Qt5 COMPONENTS Core Widgets QUIET)
        if(NOT Qt5_FOUND)
            message(FATAL_ERROR "Qt not found - install Qt6 or set GSE_BUILD_GUI=OFF")
        endif()
    endif()
endif()


# ============================================================================
# Print configuration summary
# ============================================================================
message(STATUS "")
message(STATUS "=== Genomic Stream Engine Configuration ===")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "")
message(STATUS "Options:")
message(STATUS "  Build tests:        ${GSE_BUILD_TESTS}")
message(STATUS "  Build plugins:    ${GSE_BUILD_PLUGINS}")
message(STATUS "  Build generators: ${GSE_BUILD_GENERATORS}")
message(STATUS "  Build GUI:        ${GSE_BUILD_GUI}")
message(STATUS "  Use SeqAn3:       ${GSE_USE_SEQAN3}")
message(STATUS "  Use HTSlib:       ${GSE_USE_HTSLIB}")
message(STATUS "")
message(STATUS "Dependencies:")
message(STATUS "  nlohmann/json:    ${nlohmann_json_SOURCE_DIR} (bundled)")
if(GSE_USE_SEQAN3 AND TARGET seqan3::seqan3)
    message(STATUS "  SeqAn3:           ${seqan3_SOURCE_DIR} (bundled)")
elseif(GSE_USE_SEQAN3)
    message(STATUS "  SeqAn3:           (not available)")
endif()
if(ZLIB_FOUND)
    message(STATUS "  ZLIB:             ${ZLIB_VERSION_STRING} (system)")
else()
    message(STATUS "  ZLIB:             (not found)")
endif()
if(GSE_USE_HTSLIB AND HTSLIB_FOUND)
    message(STATUS "  HTSlib:           ${HTSLIB_VERSION} (system)")
elseif(GSE_USE_HTSLIB)
    message(STATUS "  HTSlib:           (not found)")
endif()
message(STATUS "===========================================")
message(STATUS "")

# ============================================================================
# WSL Plugins-Only Mode
# ============================================================================
if(BUILD_PLUGINS_ONLY)
    message(STATUS "=== WSL PLUGINS-ONLY MODE ===")
    message(STATUS "Building only C++ plugins for cross-compilation")
    message(STATUS "Output: target/plugins/")
    
    # Override output directory for WSL builds
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/target/plugins)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/target/plugins)
    
    # Force-enable plugins and SeqAn3
    set(GSE_BUILD_PLUGINS ON)
    set(GSE_BUILD_GENERATORS OFF)
    set(GSE_BUILD_TESTS OFF)
    set(GSE_BUILD_GUI OFF)
    set(GSE_USE_SEQAN3 ON)
    set(GSE_USE_HTSLIB ON)
endif()

# ============================================================================
# Subdirectories
# ============================================================================
if(GSE_BUILD_PLUGINS)
    add_subdirectory(cpp_plugins)
endif()

if(GSE_BUILD_GENERATORS AND NOT BUILD_PLUGINS_ONLY)
    add_subdirectory(data_generators)
endif()

if(GSE_BUILD_GUI AND NOT BUILD_PLUGINS_ONLY)
    add_subdirectory(qt_gui)
endif()

if(GSE_BUILD_TESTS AND NOT BUILD_PLUGINS_ONLY)
    add_subdirectory(cpp_tests)
endif()

# ============================================================================
# Demo application (Traditional parser)
# ============================================================================
# Must be after add_subdirectory(cpp_plugins) to link with genomic_engine
find_package(Threads REQUIRED)

add_executable(demo_simple
    demo/demo_simple.cpp
)
target_link_libraries(demo_simple PRIVATE
    genomic_engine
    Threads::Threads
)
target_compile_features(demo_simple PRIVATE cxx_std_23)

set_target_properties(demo_simple PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
message(STATUS "Demo: demo_simple enabled")

# ============================================================================
# Install configuration
# ============================================================================
include(GNUInstallDirs)

# Package configuration
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/genomic_stream_engineConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/genomic_stream_engineConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/genomic_stream_engine
)

# ============================================================================
# CPack configuration for packaging
# ============================================================================
set(CPACK_PACKAGE_NAME "genomic-stream-engine")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "High-performance genomic data processing")
set(CPACK_PACKAGE_VENDOR "GenomicStreamEngine")
set(CPACK_PACKAGE_CONTACT "support@example.com")

if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
elseif(APPLE)
    set(CPACK_GENERATOR "TGZ;DragNDrop")
else()
    set(CPACK_GENERATOR "TGZ;DEB;RPM")
endif()

include(CPack)
