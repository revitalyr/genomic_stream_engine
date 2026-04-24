# Tests for Genomic Stream Engine - using Catch2 v3
# This is built as part of the main project

cmake_minimum_required(VERSION 3.20)

# Source files for the library under test
# Note: We link with genomic_engine library instead of recompiling sources to avoid ODR violations
# Data generators are still compiled directly for testing
set(LIBRARY_SOURCES
    # Data generators (for testing)
    ../data_generators/src/fastq_generator.cpp
    ../data_generators/src/vcf_generator.cpp
    ../data_generators/src/bam_generator.cpp
)

# Test source files
set(TEST_SOURCES
    test_main.cpp
    test_fastq_parser.cpp
    test_kmer_index.cpp
    test_genomic_engine.cpp
    test_plugin_api.cpp
    test_data_generators.cpp
    test_vcf_generator.cpp
    test_bam_generator.cpp
)

# Add SeqAn3-specific tests only if SeqAn3 is available
if(TARGET seqan3::seqan3)
    list(APPEND TEST_SOURCES test_seqan_fastq.cpp)
endif()

# Create test executable
add_executable(genomic_tests
    ${TEST_SOURCES}
    ${LIBRARY_SOURCES}
)

# C++23 standard required for SeqAn3
target_compile_features(genomic_tests PRIVATE cxx_std_23)

# Disable LTO for tests to avoid linking issues
set_target_properties(genomic_tests PROPERTIES
    INTERPROCEDURAL_OPTIMIZATION FALSE
)

# MSVC-specific: Enable proper __cplusplus macro and C++23 support
if(MSVC)
    target_compile_options(genomic_tests PRIVATE 
        /Zc:__cplusplus  # Enable correct __cplusplus macro
        /permissive-     # Strict standard conformance
    )
endif()

# Target-based include directories
target_include_directories(genomic_tests PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../cpp_plugins/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../cpp_plugins/seqan_kmer/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../data_generators/include>
)

# Link dependencies
target_link_libraries(genomic_tests PRIVATE 
    genomic_engine
    Catch2::Catch2WithMain
    nlohmann_json::nlohmann_json
)

if(ZLIB_FOUND)
    target_link_libraries(genomic_tests PRIVATE ZLIB::ZLIB)
endif()

if(TARGET seqan3::seqan3)
    target_link_libraries(genomic_tests PRIVATE seqan3::seqan3)
endif()

# Register tests with CTest
add_test(NAME GenomicEngineTests COMMAND genomic_tests)

# Also create a custom target for running tests
add_custom_target(run_tests
    COMMAND ${CMAKE_CTEST_COMMAND} -V
    DEPENDS genomic_tests
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running Genomic Stream Engine tests..."
)
