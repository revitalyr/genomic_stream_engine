#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include "../cpp_plugins/include/genomic_engine.h"
#include "../cpp_plugins/include/genomic_data.h"

TEST_CASE("GenomicEngine - Constructor", "[genomic_engine]") {
    SECTION("Creates engine with specified k-mer size") {
        GenomicEngine engine(5);
        REQUIRE(engine.get_read_count() == 0);
        REQUIRE(engine.get_index_size() == 0);
    }
}

TEST_CASE("GenomicEngine - Loading FASTQ", "[genomic_engine]") {
    // Create a temporary FASTQ file
    std::ofstream test_file("test.fastq");
    test_file << "@read1\nACTGTTACGAT\n+\nFFFFFFFFFFF\n";
    test_file << "@read2\nTTTAAACCCGG\n+\nFFFFFFFFFFF\n";
    test_file.close();
    
    GenomicEngine engine(5);
    
    SECTION("Loading file increases read count") {
        engine.load_fastq("test.fastq");
        REQUIRE(engine.get_read_count() == 2);
    }
    
    SECTION("Loading file increases index size") {
        engine.load_fastq("test.fastq");
        REQUIRE(engine.get_index_size() > 0);
    }
    
    SECTION("Loading non-existent file throws exception") {
        REQUIRE_THROWS(engine.load_fastq("nonexistent.fastq"));
    }
    
    // Clean up
    std::remove("test.fastq");
}

TEST_CASE("GenomicEngine - Querying", "[genomic_engine]") {
    // Create a temporary FASTQ file
    std::ofstream test_file("test.fastq");
    test_file << "@read1\nACTGTTACGAT\n+\nFFFFFFFFFFF\n";
    test_file << "@read2\nTTTAAACCCGG\n+\nFFFFFFFFFFF\n";
    test_file.close();
    
    GenomicEngine engine(5);
    engine.load_fastq("test.fastq");
    
    SECTION("Find existing pattern") {
        const auto* matches = engine.query("ACTGT");
        REQUIRE(matches != nullptr);
        REQUIRE(matches->size() > 0);
    }
    
    SECTION("Find non-existing pattern returns nullptr") {
        const auto* matches = engine.query("ZZZZZ");
        REQUIRE(matches == nullptr);
    }
    
    SECTION("Query returns correct match data") {
        const auto* matches = engine.query("ACTGT");
        REQUIRE(matches != nullptr);
        REQUIRE(matches->size() == 1);
        REQUIRE((*matches)[0].read_id == 0);
        REQUIRE((*matches)[0].position == 0);
    }
    
    // Clean up
    std::remove("test.fastq");
}
