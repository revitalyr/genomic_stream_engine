cmake_minimum_required(VERSION 3.20)
project(genomic_engine_plugins VERSION 0.1.0 LANGUAGES CXX)

# Skip C++ modules build for clang-cl on Windows only
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND MSVC)
    message(STATUS "Skipping C++20 modules plugins for clang-cl")
    return()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for modern C++ and performance
if(MSVC)
    add_compile_options(/W4 /std:c++latest /experimental:module)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # Clang with proper C++20 modules support
    add_compile_options(-Wall -Wextra -std=c++20 -fmodules)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native)
    endif()
else()
    # GCC or other compilers
    add_compile_options(-Wall -Wextra -std=c++20 -fmodules-ts)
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

# Module interface files
set(MODULE_SOURCES
    include/genomic_data.ixx
    include/fastq_parser.ixx
    include/kmer_index.ixx
    include/genomic_engine.ixx
)

# Create shared library for FFI
add_library(genomic_engine SHARED ${SOURCES} ${MODULE_SOURCES})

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

# Set C++20 module properties for module interface files
set_source_files_properties(${MODULE_SOURCES} PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_FLAGS "/experimental:module"
)

# Set module implementation file properties
set_source_files_properties(
    src/fastq_parser.cpp
    src/kmer_index.cpp
    src/genomic_engine.cpp
    PROPERTIES
    COMPILE_FLAGS "/experimental:module"
)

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
