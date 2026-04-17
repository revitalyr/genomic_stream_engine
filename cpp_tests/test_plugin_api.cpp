// test_plugin_api.cpp - Tests for plugin API and registry

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "plugin_api.h"
#include <cstring>
#include <string>

// Note: plugin_api.h uses global namespace for C ABI compatibility

TEST_CASE("Plugin API version is correct", "[plugin][api]") {
    REQUIRE(GENOMIC_PLUGIN_API_VERSION == 1);
}

TEST_CASE("PluginCapability flags work correctly", "[plugin][api]") {
    SECTION("Individual capabilities") {
        REQUIRE(static_cast<uint32_t>(PluginCapability::None) == 0);
        REQUIRE(static_cast<uint32_t>(PluginCapability::FastqInput) == 0x1);
        REQUIRE(static_cast<uint32_t>(PluginCapability::JsonExport) == 0x100);
    }
    
    SECTION("Capability combination") {
        auto combined = PluginCapability::FastqInput | PluginCapability::KmerOutput;
        REQUIRE(hasCapability(combined, PluginCapability::FastqInput));
        REQUIRE(hasCapability(combined, PluginCapability::KmerOutput));
        REQUIRE_FALSE(hasCapability(combined, PluginCapability::JsonExport));
    }
}

TEST_CASE("InputType enum values are distinct", "[plugin][api]") {
    REQUIRE(static_cast<uint32_t>(InputType::Unknown) == 0);
    REQUIRE(static_cast<uint32_t>(InputType::Fastq) != static_cast<uint32_t>(InputType::Fasta));
    REQUIRE(static_cast<uint32_t>(InputType::Bam) != static_cast<uint32_t>(InputType::Vcf));
}

TEST_CASE("OutputFormat enum values", "[plugin][api]") {
    REQUIRE(static_cast<uint32_t>(OutputFormat::Default) == 0);
    REQUIRE(static_cast<uint32_t>(OutputFormat::Json) == 1);
    REQUIRE(static_cast<uint32_t>(OutputFormat::Binary) == 2);
}

TEST_CASE("Plugin function name constants", "[plugin][api]") {
    REQUIRE(std::string(PLUGIN_INFO_FUNC) == "plugin_info");
    REQUIRE(std::string(PLUGIN_CREATE_FUNC) == "plugin_create");
    REQUIRE(std::string(PLUGIN_DESTROY_FUNC) == "plugin_destroy");
    REQUIRE(std::string(PLUGIN_PROCESS_FUNC) == "plugin_process");
    REQUIRE(std::string(PLUGIN_FREE_RESULT_FUNC) == "plugin_free_result");
}

TEST_CASE("ProcessResult default initialization", "[plugin][api]") {
    ProcessResult result{};
    REQUIRE(result.success == 0);
    REQUIRE(result.error_message == nullptr);
    REQUIRE(result.output_data == nullptr);
    REQUIRE(result.output_size == 0);
    REQUIRE(result.format == OutputFormat::Default);
}

TEST_CASE("InputData initialization", "[plugin][api]") {
    InputData input{};
    input.type = InputType::Fastq;
    input.filepath = "test.fastq";
    input.kmer_size = 31;
    input.flags = 0x1;
    
    REQUIRE(input.type == InputType::Fastq);
    REQUIRE(std::string(input.filepath) == "test.fastq");
    REQUIRE(input.kmer_size == 31);
    REQUIRE(input.flags == 0x1);
}
