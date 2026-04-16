cmake_minimum_required(VERSION 3.20)
project(genomic_engine_plugins VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for modern C++ and performance
if(MSVC)
    add_compile_options(/W4 /std:c++latest /experimental:module)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
else()
    add_compile_options(-Wall -Wextra -std=c++23 -fmodules-ts)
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

# Create shared library for FFI
add_library(genomic_engine SHARED ${SOURCES})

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
