cmake_minimum_required(VERSION 3.20)
project(genomic_engine_plugins VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for modern C++ and performance
if(MSVC)
    add_compile_options(/W4 /O2 /std:c++23)
else()
    add_compile_options(-Wall -Wextra -O3 -march=native)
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
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../target/debug
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../target/debug
)

# Platform-specific library naming
if(WIN32)
    set_target_properties(genomic_engine PROPERTIES
        OUTPUT_NAME "genomic_engine"
        PREFIX ""
        SUFFIX ".dll"
    )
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
