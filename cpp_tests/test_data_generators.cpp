// test_data_generators.cpp - Tests for data generators

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "fastq_generator.h"
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;
using namespace genomic;

TEST_CASE("FastqGenerator configuration", "[generators][fastq]") {
    FastqGeneratorConfig config;
    config.num_reads = 100;
    config.min_length = 50;
    config.max_length = 150;
    config.gc_bias = 0.5;
    config.seed = 42;
    
    REQUIRE(config.num_reads == 100);
    REQUIRE(config.min_length == 50);
    REQUIRE(config.max_length == 150);
    REQUIRE(config.gc_bias == Catch::Approx(0.5));
    REQUIRE(config.seed == 42);
}

TEST_CASE("FastqGenerator creates valid sequences", "[generators][fastq]") {
    FastqGeneratorConfig config;
    config.num_reads = 10;
    config.min_length = 30;
    config.max_length = 30;
    config.seed = 42;
    
    FastqGenerator gen(config);
    auto read = gen.generateRead(0);
    
    REQUIRE(!read.id.empty());
    REQUIRE(!read.sequence.empty());
    REQUIRE(!read.quality.empty());
    REQUIRE(read.sequence.length() == read.quality.length());
}

TEST_CASE("FastqGenerator GC bias effect", "[generators][fastq]") {
    SECTION("High GC bias produces more G/C") {
        FastqGeneratorConfig config;
        config.num_reads = 1000;
        config.gc_bias = 0.8;
        config.seed = 42;
        
        FastqGenerator gen(config);
        auto reads = gen.generateReads(100);
        
        int gc_count = 0;
        int total_bases = 0;
        
        for (const auto& read : reads) {
            for (char base : read.sequence) {
                total_bases++;
                if (base == 'G' || base == 'C') {
                    gc_count++;
                }
            }
        }
        
        double gc_content = static_cast<double>(gc_count) / total_bases;
        REQUIRE(gc_content > 0.6);  // Should be higher than 0.5
    }
}

TEST_CASE("generateReferenceSequence produces valid DNA", "[generators][fastq]") {
    auto seq = generateReferenceSequence(100, 0.5, 42);
    
    REQUIRE(seq.length() == 100);
    
    // Check only valid DNA bases
    for (char c : seq) {
        REQUIRE((c == 'A' || c == 'C' || c == 'G' || c == 'T'));
    }
}

TEST_CASE("validateFastq detects invalid files", "[generators][fastq]") {
    // Create a temporary invalid FASTQ file
    std::string temp_file = "test_invalid.fastq";
    {
        std::ofstream file(temp_file);
        file << "@read1\n";
        file << "ACGT\n";
        file << "+\n";
        file << "!!!\n";  // Wrong quality length
    }
    
    REQUIRE_FALSE(validateFastq(temp_file));
    
    fs::remove(temp_file);
}

TEST_CASE("FastqRead structure", "[generators][fastq]") {
    FastqRead read;
    read.id = "@test_read";
    read.sequence = "ACGTACGT";
    read.quality = "IIIIIIII";
    read.description = " length=8";
    
    REQUIRE(read.id == "@test_read");
    REQUIRE(read.sequence == "ACGTACGT");
    REQUIRE(read.quality == "IIIIIIII");
}
