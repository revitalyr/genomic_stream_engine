cmake_minimum_required(VERSION 3.20)
project(genomic_stream_engine VERSION 0.1.0 LANGUAGES CXX)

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

# ============================================================================
# C++ Standard
# ============================================================================
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================================
# Output directories
# ============================================================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ============================================================================
# Include dependency management
# ============================================================================
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
include(Dependencies)

# ============================================================================
# Compiler warnings and flags
# ============================================================================
# Detect clang-cl (Clang on Windows)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND MSVC)
    message(STATUS "Using clang-cl for C++23 support")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Xclang -fcxx-exceptions")
    add_compile_options(/W4)
    # Enable standard C++23 ranges
    add_compile_options(/std:c++latest)
    
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
elseif(MSVC)
    add_compile_options(/W4 /permissive-)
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
    
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native -flto)
        add_link_options(-flto)
    endif()
    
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
# Dependencies - nlohmann/json (required)
# ============================================================================
fetch_nlohmann_json()

# ============================================================================
# Dependencies - SeqAn3 (optional but recommended)
# ============================================================================
if(GSE_USE_SEQAN3)
    fetch_seqan3()
endif()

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
# Subdirectories
# ============================================================================
if(GSE_BUILD_PLUGINS)
    add_subdirectory(cpp_plugins)
endif()

if(GSE_BUILD_GENERATORS)
    add_subdirectory(data_generators)
endif()

if(GSE_BUILD_GUI)
    add_subdirectory(qt_gui)
endif()

if(GSE_BUILD_TESTS)
    add_subdirectory(cpp_tests)
endif()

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
