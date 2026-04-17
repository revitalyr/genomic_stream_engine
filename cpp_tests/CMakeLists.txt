# Tests for Genomic Stream Engine - using Catch2 v3
# This is built as part of the main project

cmake_minimum_required(VERSION 3.20)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../cpp_plugins/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../cpp_plugins/seqan_kmer/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../data_generators/include)

# Source files for the library under test
# Note: Some original files use C++20 modules which may not be fully supported
# We focus on testing the new plugin API and data generators
set(LIBRARY_SOURCES
    # Module-based files excluded for now:
    # ../cpp_plugins/src/fastq_parser.cpp
    # ../cpp_plugins/src/kmer_index.cpp
    # ../cpp_plugins/src/genomic_engine.cpp
    # ../cpp_plugins/src/ffi_interface.cpp
    
    # SeqAn3-based FASTQ parser and k-mer index
    # Enabled for clang++ which has proper C++23 ranges support
    ../cpp_plugins/seqan_kmer/src/seqan_fastq_parser.cpp
    ../cpp_plugins/seqan_kmer/src/robin_kmer_index.cpp
    
    # Data generators (for testing)
    ../data_generators/src/fastq_generator.cpp
    ../data_generators/src/vcf_generator.cpp
    ../data_generators/src/bam_generator.cpp
)

# Test source files
# Note: Excluding test_fastq_parser.cpp, test_kmer_index.cpp, test_genomic_engine.cpp
# as they depend on module-based sources
set(TEST_SOURCES
    test_main.cpp
    test_plugin_api.cpp
    test_data_generators.cpp
    test_vcf_generator.cpp
    test_bam_generator.cpp
    test_seqan_fastq.cpp
)

# Create test executable
add_executable(genomic_tests
    ${TEST_SOURCES}
    ${LIBRARY_SOURCES}
)

# C++23 standard required for SeqAn3
target_compile_features(genomic_tests PRIVATE cxx_std_23)
set_target_properties(genomic_tests PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# MSVC-specific: Enable proper __cplusplus macro and C++23 support
if(MSVC)
    target_compile_options(genomic_tests PRIVATE 
        /Zc:__cplusplus  # Enable correct __cplusplus macro
        /permissive-     # Strict standard conformance
    )
endif()

# Link dependencies
target_link_libraries(genomic_tests PRIVATE 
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
