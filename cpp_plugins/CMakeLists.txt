cmake_minimum_required(VERSION 3.20)
project(genomic_engine_plugins VERSION 0.1.0 LANGUAGES CXX)

# ============================================================================
# Platform Detection (inherit from parent or detect locally)
# ============================================================================
if(NOT DEFINED BUILD_ON_WSL)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        if(EXISTS "/proc/sys/fs/binfmt_misc/WSLInterop" OR EXISTS "/mnt/c/Windows")
            set(BUILD_ON_WSL TRUE)
            set(BUILD_ON_WINDOWS FALSE)
        else()
            set(BUILD_ON_WSL FALSE)
            set(BUILD_ON_WINDOWS FALSE)
        endif()
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        set(BUILD_ON_WSL FALSE)
        set(BUILD_ON_WINDOWS TRUE)
    endif()
endif()

message(STATUS "cpp_plugins: BUILD_ON_WSL = ${BUILD_ON_WSL}")
message(STATUS "cpp_plugins: BUILD_ON_WINDOWS = ${BUILD_ON_WINDOWS}")

# C++20 modules disabled - use traditional headers (modules TS requires complex dependency management)
if(BUILD_ON_WSL)
    message(STATUS "WSL: Using traditional headers (C++20 modules disabled)")
endif()

# Skip C++ modules build for Windows (MSVC or clang-cl)
if(BUILD_ON_WINDOWS)
    message(STATUS "Skipping C++20 modules plugins on Windows — use WSL build")
    return()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for modern C++ and performance
if(BUILD_ON_WSL)
    # WSL build — use GCC or Clang with traditional headers
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(STATUS "WSL + Clang: traditional header build")
        add_compile_options(-Wall -Wextra -std=c++20)
    else()
        # GCC
        message(STATUS "WSL + GCC: traditional header build")
        add_compile_options(-Wall -Wextra -std=c++20)
    endif()
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native)
    endif()
elseif(MSVC)
    # Windows MSVC (should not reach here due to return() above)
    add_compile_options(/W4 /std:c++latest)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
else()
    # Native Linux or other
    add_compile_options(-Wall -Wextra -std=c++20)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native)
    endif()
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/fastq_parser.cpp
    src/kmer_index.cpp
    src/genomic_engine.cpp
    src/ffi_interface.cpp
)

# Module interface files (ISO C++20 .mpp format)
set(MODULE_SOURCES
    include/genomic_data.mpp
    include/fastq_parser.mpp
    include/kmer_index.mpp
    include/genomic_engine.mpp
    include/ffi_interface.mpp
)

# Create shared library for FFI (using traditional headers, not modules)
add_library(genomic_engine SHARED ${SOURCES})
foreach(m ${MODULE_SOURCES})
    set_source_files_properties(${m} PROPERTIES HEADER_FILE_ONLY TRUE)
endforeach()

# Link dependencies
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(genomic_engine PRIVATE nlohmann_json::nlohmann_json)
elseif(TARGET nlohmann_json)
    target_link_libraries(genomic_engine PRIVATE nlohmann_json)
endif()

if(ZLIB_FOUND)
    target_link_libraries(genomic_engine PRIVATE ZLIB::ZLIB)
    target_compile_definitions(genomic_engine PRIVATE HAS_ZLIB)
endif()

# Set C++20 module properties for module interface files (MSVC only)
if(MSVC)
    set_source_files_properties(${MODULE_SOURCES} PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "/experimental:module"
    )

    # Set module implementation file properties (MSVC only)
    set_source_files_properties(
        src/fastq_parser.cpp
        src/kmer_index.cpp
        src/genomic_engine.cpp
        PROPERTIES
        COMPILE_FLAGS "/experimental:module"
    )
endif()

# Set output directory
set_target_properties(genomic_engine PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/build
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/build
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/build
)

# Platform-specific library naming
if(WIN32)
    set_target_properties(genomic_engine PROPERTIES
        OUTPUT_NAME "genomic_engine"
        PREFIX ""
        SUFFIX ".dll"
    )
    # Export symbols for DLL
    target_compile_definitions(genomic_engine PRIVATE GENOMIC_ENGINE_EXPORTS)
elseif(APPLE)
    set_target_properties(genomic_engine PROPERTIES
        OUTPUT_NAME "genomic_engine"
        PREFIX "lib"
        SUFFIX ".dylib"
    )
else()
    set_target_properties(genomic_engine PROPERTIES
        OUTPUT_NAME "genomic_engine"
        PREFIX "lib"
        SUFFIX ".so"
    )
endif()

# Install targets
install(TARGETS genomic_engine
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
