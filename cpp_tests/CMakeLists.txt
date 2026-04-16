cmake_minimum_required(VERSION 3.20)
project(genomic_engine_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../cpp_plugins/include)

# Download Catch2 if not available
include(FetchContent)
FetchContent_Declare(
    catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.0
)
FetchContent_MakeAvailable(catch2)

# Source files for the library under test
set(PLUGIN_SOURCES
    ../cpp_plugins/src/fastq_parser.cpp
    ../cpp_plugins/src/kmer_index.cpp
    ../cpp_plugins/src/genomic_engine.cpp
)

# Test source files
set(TEST_SOURCES
    test_fastq_parser.cpp
    test_kmer_index.cpp
    test_genomic_engine.cpp
)

# Create test executable
add_executable(genomic_tests
    ${TEST_SOURCES}
    ${PLUGIN_SOURCES}
)

# Link Catch2
target_link_libraries(genomic_tests PRIVATE Catch2::Catch2WithMain)

# Enable testing
enable_testing()

# Add test
add_test(NAME GenomicEngineTests COMMAND genomic_tests)
