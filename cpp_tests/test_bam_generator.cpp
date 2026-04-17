// test_bam_generator.cpp - Tests for BAM/SAM generator

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "bam_generator.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using namespace genomic;

TEST_CASE("BamGeneratorConfig default values", "[generators][bam]") {
    BamGeneratorConfig config;
    
    REQUIRE(config.num_reads == 100000);
    REQUIRE(config.read_length == 150);
    REQUIRE(config.reference_length == 100000000);
    REQUIRE(config.coverage == Catch::Approx(30.0));
    REQUIRE(config.paired_end == true);
    REQUIRE(config.seed == 42);
}

TEST_CASE("SamFlag enum values", "[generators][bam]") {
    REQUIRE(static_cast<uint16_t>(SamFlag::Paired) == 0x1);
    REQUIRE(static_cast<uint16_t>(SamFlag::ProperPair) == 0x2);
    REQUIRE(static_cast<uint16_t>(SamFlag::Unmapped) == 0x4);
    REQUIRE(static_cast<uint16_t>(SamFlag::Reverse) == 0x10);
    REQUIRE(static_cast<uint16_t>(SamFlag::Duplicate) == 0x400);
}

TEST_CASE("SamFlag bitwise operations", "[generators][bam]") {
    uint16_t flags = SamFlag::Paired | SamFlag::ProperPair;
    
    REQUIRE((flags & static_cast<uint16_t>(SamFlag::Paired)) != 0);
    REQUIRE((flags & static_cast<uint16_t>(SamFlag::ProperPair)) != 0);
    REQUIRE((flags & static_cast<uint16_t>(SamFlag::Unmapped)) == 0);
}

TEST_CASE("BamGenerator creates valid alignment", "[generators][bam]") {
    BamGeneratorConfig config;
    config.num_reads = 10;
    config.read_length = 50;
    config.seed = 42;
    
    BamGenerator gen(config);
    auto aln = gen.generateAlignment(0);
    
    REQUIRE(!aln.qname.empty());
    REQUIRE(aln.pos > 0);
    REQUIRE(aln.pos <= config.reference_length);
    REQUIRE(aln.seq.length() == config.read_length);
    REQUIRE(aln.qual.length() == config.read_length);
    REQUIRE(aln.mapq <= 60);
}

TEST_CASE("BamGenerator paired-end alignment", "[generators][bam]") {
    BamGeneratorConfig config;
    config.num_reads = 10;
    config.read_length = 50;
    config.paired_end = true;
    config.seed = 42;
    
    BamGenerator gen(config);
    auto [aln1, aln2] = gen.generatePairedAlignment(0);
    
    REQUIRE(aln1.qname == aln2.qname);
    REQUIRE((aln1.flag & static_cast<uint16_t>(SamFlag::Read1)) != 0);
    REQUIRE((aln2.flag & static_cast<uint16_t>(SamFlag::Read2)) != 0);
    REQUIRE(aln1.rnext == "=");
    REQUIRE(aln2.rnext == "=");
    REQUIRE(aln1.pnext == aln2.pos);
    REQUIRE(aln2.pnext == aln1.pos);
}

TEST_CASE("BamGenerator generates expected number of alignments", "[generators][bam]") {
    BamGeneratorConfig config;
    config.num_reads = 10;  // Small number for test speed
    config.seed = 42;
    
    BamGenerator gen(config);
    auto alignments = gen.generateAlignments();
    
    // For paired_end, num_reads/2 pairs are generated, each pair = 2 alignments
    // So 10 num_reads / 2 = 5 pairs * 2 = 10 alignments
    // But generateAlignments() with paired_end produces num_reads alignments (config_.num_reads / 2 pairs)
    REQUIRE(alignments.size() == 10);  // 5 pairs * 2
}

TEST_CASE("writeSamHeader produces valid header", "[generators][bam]") {
    std::ostringstream oss;
    
    writeSamHeader(oss, "chr1", 1000000);
    
    std::string header = oss.str();
    REQUIRE(header.find("@HD") != std::string::npos);
    REQUIRE(header.find("@SQ") != std::string::npos);
    REQUIRE(header.find("SN:chr1") != std::string::npos);
    REQUIRE(header.find("LN:1000000") != std::string::npos);
}

TEST_CASE("BamGenerator SAM file generation", "[generators][bam]") {
    std::string temp_file = "test_generated.sam";
    
    BamGeneratorConfig config;
    config.num_reads = 20;  // Will generate 10 pairs = 20 alignments
    config.seed = 42;
    
    BamGenerator gen(config);
    REQUIRE(gen.writeToSam(temp_file));
    
    // Check file was created
    REQUIRE(fs::exists(temp_file));
    
    // Check file has valid SAM content
    {
        std::ifstream file(temp_file);
        std::string line;
        bool has_header = false;
        int alignment_count = 0;
        
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (line[0] == '@') {
                has_header = true;
            } else {
                alignment_count++;
            }
        }
        file.close();
        
        REQUIRE(has_header);
        REQUIRE(alignment_count == 20);  // 10 pairs * 2 alignments
    }
    
    fs::remove(temp_file);
}

TEST_CASE("flagToString converts flags correctly", "[generators][bam]") {
    uint16_t flag = SamFlag::Paired | SamFlag::ProperPair | SamFlag::Read1;
    std::string str = flagToString(flag);
    
    REQUIRE(str.find("PAIRED") != std::string::npos);
    REQUIRE(str.find("PROPER_PAIR") != std::string::npos);
    REQUIRE(str.find("READ1") != std::string::npos);
}
