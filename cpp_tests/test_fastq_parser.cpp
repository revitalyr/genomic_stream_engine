#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <sstream>
#include "../cpp_plugins/include/fastq_parser.h"
#include "../cpp_plugins/include/genomic_data.h"

TEST_CASE("FastqParser - Constructor and file opening", "[fastq_parser]") {
    // Create a temporary FASTQ file for testing
    std::ofstream test_file("test.fastq");
    test_file << "@read1\nACTGTTACGAT\n+\nFFFFFFFFFFF\n";
    test_file.close();
    
    SECTION("Valid file opens successfully") {
        FastqParser parser("test.fastq");
        REQUIRE(parser.is_open() == true);
    }
    
    SECTION("Invalid file throws exception") {
        REQUIRE_THROWS(FastqParser("nonexistent.fastq"));
    }
    
    // Clean up
    std::remove("test.fastq");
}

TEST_CASE("FastqParser - Reading reads", "[fastq_parser]") {
    // Create a temporary FASTQ file with multiple reads
    std::ofstream test_file("test.fastq");
    test_file << "@read1\nACTGTTACGAT\n+\nFFFFFFFFFFF\n";
    test_file << "@read2\nTTTAAACCCGG\n+\nFFFFFFFFFFF\n";
    test_file.close();
    
    FastqParser parser("test.fastq");
    Read read;
    
    SECTION("First read is read correctly") {
        REQUIRE(parser.next(read) == true);
        REQUIRE(read.id == "@read1");
        REQUIRE(read.sequence == "ACTGTTACGAT");
        REQUIRE(read.quality == "FFFFFFFFFFF");
    }
    
    SECTION("Second read is read correctly") {
        parser.next(read); // Skip first read
        REQUIRE(parser.next(read) == true);
        REQUIRE(read.id == "@read2");
        REQUIRE(read.sequence == "TTTAAACCCGG");
        REQUIRE(read.quality == "FFFFFFFFFFF");
    }
    
    SECTION("Returns false when no more reads") {
        parser.next(read);
        parser.next(read);
        REQUIRE(parser.next(read) == false);
    }
    
    // Clean up
    std::remove("test.fastq");
}
