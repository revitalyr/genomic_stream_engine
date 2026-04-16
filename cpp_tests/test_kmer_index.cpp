#include <catch2/catch_test_macros.hpp>
#include "../cpp_plugins/include/kmer_index.h"
#include "../cpp_plugins/include/genomic_data.h"

TEST_CASE("KmerIndex - Constructor", "[kmer_index]") {
    SECTION("Creates index with specified k-mer size") {
        KmerIndex index(5);
        REQUIRE(index.get_kmer_size() == 5);
    }
    
    SECTION("Creates index with different k-mer size") {
        KmerIndex index(10);
        REQUIRE(index.get_kmer_size() == 10);
    }
}

TEST_CASE("KmerIndex - Adding reads", "[kmer_index]") {
    KmerIndex index(5);
    
    SECTION("Empty index has size 0") {
        REQUIRE(index.size() == 0);
    }
    
    SECTION("Adding read increases index size") {
        Read read;
        read.id = "read1";
        read.sequence = "ACTGTTACGAT";
        read.quality = "FFFFFFFFFFF";
        
        index.add_read(read, 0);
        REQUIRE(index.size() > 0);
    }
    
    SECTION("Read shorter than k-mer size is ignored") {
        Read read;
        read.id = "read1";
        read.sequence = "ACT";
        read.quality = "FFF";
        
        size_t size_before = index.size();
        index.add_read(read, 0);
        REQUIRE(index.size() == size_before);
    }
}

TEST_CASE("KmerIndex - Finding patterns", "[kmer_index]") {
    KmerIndex index(5);
    
    // Add a read
    Read read;
    read.id = "read1";
    read.sequence = "ACTGTTACGAT";
    read.quality = "FFFFFFFFFFF";
    index.add_read(read, 0);
    
    SECTION("Find existing pattern") {
        const auto* matches = index.find("ACTGT");
        REQUIRE(matches != nullptr);
        REQUIRE(matches->size() > 0);
    }
    
    SECTION("Find non-existing pattern returns nullptr") {
        const auto* matches = index.find("ZZZZZ");
        REQUIRE(matches == nullptr);
    }
    
    SECTION("Match contains correct read ID and position") {
        const auto* matches = index.find("ACTGT");
        REQUIRE(matches != nullptr);
        REQUIRE(matches->size() == 1);
        REQUIRE((*matches)[0].read_id == 0);
        REQUIRE((*matches)[0].position == 0);
    }
}
