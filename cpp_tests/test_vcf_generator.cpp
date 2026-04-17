// test_vcf_generator.cpp - Tests for VCF generator

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "vcf_generator.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using namespace genomic;

TEST_CASE("VcfGeneratorConfig default values", "[generators][vcf]") {
    VcfGeneratorConfig config;
    
    REQUIRE(config.num_variants == 10000);
    REQUIRE(config.num_chromosomes == 22);
    REQUIRE(config.chrom_length == 100000000);
    REQUIRE(config.snp_rate == Catch::Approx(0.9));
    REQUIRE(config.ti_tv_ratio == Catch::Approx(2.0));
    REQUIRE(config.seed == 42);
}

TEST_CASE("VcfGenerator creates valid SNPs", "[generators][vcf]") {
    VcfGeneratorConfig config;
    config.num_variants = 100;
    config.seed = 42;
    
    VcfGenerator gen(config);
    auto var = gen.generateVariant(0);
    
    REQUIRE(!var.chrom.empty());
    REQUIRE(var.pos > 0);
    REQUIRE(var.pos <= config.chrom_length);
    REQUIRE(var.ref.length() == 1);
    REQUIRE(var.alt.length() == 1);
    REQUIRE(var.ref != var.alt);
    REQUIRE(var.qual > 0);
}

TEST_CASE("VcfGenerator Ti/Tv ratio control", "[generators][vcf]") {
    SECTION("High Ti/Tv ratio produces more transitions") {
        VcfGeneratorConfig config;
        config.num_variants = 1000;
        config.ti_tv_ratio = 4.0;  // 4:1 ratio
        config.seed = 42;
        
        VcfGenerator gen(config);
        auto variants = gen.generateVariants();
        
        double ratio = calculateTiTvRatio(variants);
        // Should be closer to 4.0 than to 2.0
        REQUIRE(ratio > 2.5);
    }
}

TEST_CASE("VcfGenerator variant classification", "[generators][vcf]") {
    VcfGeneratorConfig config;
    config.num_variants = 100;
    config.snp_rate = 1.0;  // Only SNPs
    config.seed = 42;
    
    VcfGenerator gen(config);
    auto variants = gen.generateVariants();
    
    for (const auto& var : variants) {
        REQUIRE(var.type == VariantType::Snp);
        REQUIRE(var.ref.length() == 1);
        REQUIRE(var.alt.length() == 1);
    }
}

TEST_CASE("VcfGeneratorStats tracking", "[generators][vcf]") {
    VcfGeneratorConfig config;
    config.num_variants = 100;
    config.seed = 42;
    
    VcfGenerator gen(config);
    gen.generateVariants();
    
    auto stats = gen.getStats();
    
    REQUIRE(stats.snps > 0);
    REQUIRE(stats.transitions + stats.transversions == stats.snps);
}

TEST_CASE("writeVcfHeader produces valid header", "[generators][vcf]") {
    std::ostringstream oss;
    std::vector<std::string> samples = {"SAMPLE1", "SAMPLE2"};
    
    writeVcfHeader(oss, samples);
    
    std::string header = oss.str();
    REQUIRE(header.find("##fileformat=VCFv4.2") != std::string::npos);
    REQUIRE(header.find("#CHROM") != std::string::npos);
    REQUIRE(header.find("SAMPLE1") != std::string::npos);
    REQUIRE(header.find("SAMPLE2") != std::string::npos);
}

TEST_CASE("VcfGenerator write and read", "[generators][vcf]") {
    std::string temp_file = "test_generated.vcf";
    
    VcfGeneratorConfig config;
    config.num_variants = 50;
    config.seed = 42;
    
    VcfGenerator gen(config);
    REQUIRE(gen.writeToFile(temp_file));
    
    // Check file was created
    REQUIRE(fs::exists(temp_file));
    
    // Check file has content
    {
        std::ifstream file(temp_file);
        std::string line;
        int line_count = 0;
        while (std::getline(file, line)) {
            line_count++;
        }
        file.close();
        
        // Header lines + variants
        REQUIRE(line_count > 50);
    }
    
    fs::remove(temp_file);
}
