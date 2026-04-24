cmake_minimum_required(VERSION 3.20)
project(seqan_kmer_plugin VERSION 0.1.0 LANGUAGES CXX)

# C++ Standard is inherited from parent

# SeqAn3 should be available from parent CMake via FetchContent
# If not, try to find it
if(NOT TARGET seqan3::seqan3)
    find_package(SeqAn3 QUIET)
endif()

# Find zlib for FASTQ decompression
if(NOT TARGET ZLIB::ZLIB)
    find_package(ZLIB QUIET)
endif()

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /std:c++latest)
    add_compile_definitions(GENOMIC_PLUGIN_EXPORTS)
else()
    add_compile_options(-Wall -Wextra -std=c++23 -fPIC)
    add_compile_definitions(GENOMIC_PLUGIN_EXPORTS)
endif()

# Source files
set(SOURCES
    src/seqan_kmer_plugin.cpp
    src/kmer_index.cpp
    src/minimizer_index.cpp
)

# Create shared library (plugin)
add_library(seqan_kmer SHARED ${SOURCES})

# Target-based include directories
target_include_directories(seqan_kmer PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../data_generators/include>
)

# Link SeqAn3 if available
if(TARGET seqan3::seqan3)
    target_link_libraries(seqan_kmer PRIVATE seqan3::seqan3)
elseif(SeqAn3_FOUND)
    target_include_directories(seqan_kmer PRIVATE ${SeqAn3_INCLUDE_DIRS})
    target_compile_features(seqan_kmer PRIVATE cxx_std_23)
endif()

# Link libraries
if(TARGET ZLIB::ZLIB)
    target_link_libraries(seqan_kmer PRIVATE ZLIB::ZLIB)
    target_compile_definitions(seqan_kmer PRIVATE SEQAN3_HAS_ZLIB)
endif()

# Link nlohmann/json
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(seqan_kmer PRIVATE nlohmann_json::nlohmann_json)
endif()

# Set output directory and naming
set_target_properties(seqan_kmer PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/../build
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/../build
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/../build
)

if(WIN32)
    set_target_properties(seqan_kmer PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
    )
elseif(APPLE)
    set_target_properties(seqan_kmer PROPERTIES
        PREFIX ""
        SUFFIX ".dylib"
    )
else()
    set_target_properties(seqan_kmer PROPERTIES
        PREFIX ""
        SUFFIX ".so"
    )
endif()

# Install
install(TARGETS seqan_kmer
    LIBRARY DESTINATION plugins
    RUNTIME DESTINATION plugins
)
