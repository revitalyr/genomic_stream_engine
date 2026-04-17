// test_seqan_fastq.cpp - Catch2 tests for SeqAn3 FASTQ parser

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "seqan_fastq_parser.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
using namespace genomic;

// Helper: Create temporary FASTQ file
std::string createTempFastq(const std::vector<std::pair<std::string, std::string>>& reads) {
    std::string temp_file = "test_seqan_temp.fastq";
    std::ofstream file(temp_file);
    
    for (size_t i = 0; i < reads.size(); ++i) {
        file << "@read" << i << "\n";
        file << reads[i].first << "\n";
        file << "+\n";
        file << reads[i].second << "\n";
    }
    
    file.close();
    return temp_file;
}

void cleanupTemp(const std::string& path) {
    fs::remove(path);
}

TEST_CASE("SeqanFastqParser basic parsing", "[seqan][fastq]") {
    auto reads = GENERATE(table<std::vector<std::pair<std::string, std::string>>>({
        {{{"ACGTACGT", "IIIIIIII"}},
        {{"AAAAAAAA", "!!!!!!!!"}, {"TGCATGCA", "IIIIIIII"}},
        {{"GCGCGCGC", "~~~~~~~~"}, {{"ATATATAT", "++++++++"}, {{"NNNNNNNN", "########"}}}
    }});
    
    std::string temp_file = createTempFastq(reads);
    
    SECTION("Can parse FASTQ file") {
        SeqanFastqParser parser;
        auto result = parser.parseFile(temp_file);
        
        REQUIRE(result.size() == reads.size());
        
        for (size_t i = 0; i < reads.size(); ++i) {
            REQUIRE(result[i].sequence == reads[i].first);
            REQUIRE(result[i].quality == reads[i].second);
            REQUIRE(result[i].id.find("read" + std::to_string(i)) != std::string::npos);
        }
    }
    
    cleanupTemp(temp_file);
}

TEST_CASE("SeqanFastqParser statistics", "[seqan][fastq]") {
    std::vector<std::pair<std::string, std::string>> reads = {
        {"ACGTACGTACGT", "IIIIIIIIIIII"},
        {"TGCATGCATGCA", "IIIIIIIIIIII"},
        {"AAAAAAAAAAAA", "!!!!!!!!!!!!"}
    };
    
    std::string temp_file = createTempFastq(reads);
    
    SECTION("Computes correct statistics") {
        SeqanFastqParser parser;
        parser.parseFile(temp_file);
        
        const auto& stats = parser.getStats();
        
        REQUIRE(stats.total_reads == 3);
        REQUIRE(stats.valid_reads == 3);
        REQUIRE(stats.invalid_reads == 0);
        REQUIRE(stats.total_bases == 36);  // 3 * 12
        REQUIRE(stats.min_length == 12);
        REQUIRE(stats.max_length == 12);
    }
    
    SECTION("GC content calculation") {
        SeqanFastqParser parser;
        auto result = parser.parseFile(temp_file);
        
        REQUIRE(result[0].gc_content == Catch::Approx(50.0));  // ACGTACGTACGT = 50%
        REQUIRE(result[1].gc_content == Catch::Approx(33.33).margin(0.1));  // TGCATGCA...
        REQUIRE(result[2].gc_content == Catch::Approx(0.0));  // AAAAA...
    }
    
    cleanupTemp(temp_file);
}

TEST_CASE("SeqanFastqParser streaming", "[seqan][fastq]") {
    std::vector<std::pair<std::string, std::string>> reads;
    for (int i = 0; i < 100; ++i) {
        reads.push_back({"ACGTACGTACGTACGT", "IIIIIIIIIIIIIIII"});
    }
    
    std::string temp_file = createTempFastq(reads);
    
    SECTION("Streaming with batch callback") {
        FastqParserConfig config;
        config.batch_size = 10;
        SeqanFastqParser parser(config);
        
        int batch_count = 0;
        size_t total_reads = 0;
        
        auto callback = [&](const std::vector<FastqRead>& batch, 
                          uint64_t batch_num,
                          FastqStats& stats) {
            batch_count++;
            total_reads += batch.size();
            REQUIRE(batch.size() <= 10);
        };
        
        auto stats = parser.parseStreaming(temp_file, callback);
        
        REQUIRE(batch_count == 10);  // 100 reads / 10 per batch
        REQUIRE(total_reads == 100);
        REQUIRE(stats.total_reads == 100);
    }
    
    cleanupTemp(temp_file);
}

TEST_CASE("SeqanFastqParser validation", "[seqan][fastq]") {
    SECTION("Detects invalid bases") {
        // Create file with invalid base
        std::ofstream file("test_invalid.fastq");
        file << "@read1\n";
        file << "ACGTZACGT\n";  // Z is invalid
        file << "+\n";
        file << "IIIIIIIII\n";
        file.close();
        
        FastqParserConfig config;
        config.validate_sequences = true;
        SeqanFastqParser parser(config);
        
        auto result = parser.parseFile("test_invalid.fastq");
        
        REQUIRE(result.size() == 1);
        REQUIRE(result[0].is_valid == false);
        
        fs::remove("test_invalid.fastq");
    }
    
    SECTION("isValidFastq check") {
        std::vector<std::pair<std::string, std::string>> reads = {
            {"ACGT", "IIII"}
        };
        std::string temp_file = createTempFastq(reads);
        
        REQUIRE(SeqanFastqParser::isValidFastq(temp_file) == true);
        
        cleanupTemp(temp_file);
        
        // Create invalid file
        std::ofstream bad_file("test_bad.fastq");
        bad_file << "This is not FASTQ\n";
        bad_file.close();
        
        REQUIRE(SeqanFastqParser::isValidFastq("test_bad.fastq") == false);
        
        fs::remove("test_bad.fastq");
    }
}

TEST_CASE("K-mer encoding", "[kmer][encoding]") {
    SECTION("encodeKmer basic") {
        uint64_t kmer = encodeKmer("ACGT", 4);
        REQUIRE(kmer != UINT64_MAX);
        
        // A=00, C=01, G=10, T=11
        // ACGT = 00 01 10 11 = 0x1B = 27
        REQUIRE(kmer == 27);
    }
    
    SECTION("encodeKmer long") {
        uint64_t kmer21 = encodeKmer("ACGTACGTACGTACGTACGTA", 21);
        REQUIRE(kmer21 != UINT64_MAX);
    }
    
    SECTION("decodeKmer") {
        uint64_t kmer = encodeKmer("ACGT", 4);
        std::string decoded = decodeKmer(kmer, 4);
        REQUIRE(decoded == "ACGT");
    }
    
    SECTION("reverseComplement") {
        uint64_t kmer = encodeKmer("ACGT", 4);
        uint64_t rc = reverseComplement(kmer, 4);
        std::string rc_str = decodeKmer(rc, 4);
        REQUIRE(rc_str == "ACGT");  // Self-complementary for this case
    }
    
    SECTION("canonicalKmer") {
        uint64_t kmer1 = encodeKmer("AAA", 3);
        uint64_t kmer2 = encodeKmer("TTT", 3);
        
        uint64_t canon1 = canonicalKmer(kmer1, 3);
        uint64_t canon2 = canonicalKmer(kmer2, 3);
        
        REQUIRE(canon1 == canon2);  // AAA and TTT are reverse complements
    }
    
    SECTION("encodeKmer invalid") {
        uint64_t kmer = encodeKmer("ACGX", 4);  // X is invalid
        REQUIRE(kmer == UINT64_MAX);
    }
}

TEST_CASE("RollingKmerHasher", "[kmer][hash]") {
    SECTION("Basic rolling") {
        RollingKmerHasher hasher(4);
        
        uint64_t kmer1 = hasher.init("ACGT");
        REQUIRE(kmer1 == encodeKmer("ACGT", 4));
        
        uint64_t kmer2 = hasher.roll('A', 'A');  // Roll: ACGT -> CGTA
        REQUIRE(kmer2 == encodeKmer("CGTA", 4));
        
        uint64_t kmer3 = hasher.roll('C', 'C');  // Roll: CGTA -> GTAC
        REQUIRE(kmer3 == encodeKmer("GTAC", 4));
    }
    
    SECTION("Invalid base handling") {
        RollingKmerHasher hasher(4);
        
        uint64_t kmer = hasher.init("ACGX");  // X is invalid
        REQUIRE(kmer == UINT64_MAX);
    }
}

TEST_CASE("RobinKmerIndex basic", "[kmer][index]") {
    SECTION("Build and query") {
        KmerIndexConfig config;
        config.k = 4;
        config.canonical = true;
        
        RobinKmerIndex<uint32_t> index(config);
        index.build("ACGTACGTACGT");  // Many overlapping 4-mers
        
        REQUIRE(index.size() > 0);
        
        // Query a k-mer that exists
        auto positions = index.query("ACGT");
        REQUIRE(positions != nullptr);
        REQUIRE(positions->size() >= 1);
    }
    
    SECTION("Canonical k-mers") {
        KmerIndexConfig config;
        config.k = 3;
        config.canonical = true;
        
        RobinKmerIndex<uint32_t> index(config);
        index.build("AAATTT");  // AAA and TTT are reverse complements
        
        // Both should map to same canonical k-mer
        auto pos1 = index.query("AAA");
        auto pos2 = index.query("TTT");
        
        REQUIRE(pos1 != nullptr);
        REQUIRE(pos2 != nullptr);
        REQUIRE(pos1 == pos2);  // Same positions
    }
    
    SECTION("Non-canonical k-mers") {
        KmerIndexConfig config;
        config.k = 3;
        config.canonical = false;
        
        RobinKmerIndex<uint32_t> index(config);
        index.build("AAATTT");
        
        auto pos1 = index.query("AAA");
        auto pos2 = index.query("TTT");
        
        REQUIRE(pos1 != nullptr);
        REQUIRE(pos2 != nullptr);
        REQUIRE(pos1 != pos2);  // Different positions
    }
}

TEST_CASE("RobinKmerIndex findMatches", "[kmer][index]") {
    SECTION("Find exact matches") {
        KmerIndexConfig config;
        config.k = 4;
        
        RobinKmerIndex<uint32_t> index(config);
        index.build("ACGTACGTACGTACGT");  // Reference
        
        auto matches = index.findMatches("ACGTACGT");  // Query
        
        REQUIRE(matches.size() >= 2);  // Should find at least 2 matches
        
        for (const auto& match : matches) {
            REQUIRE(match.length == 4);  // k-mer length
        }
    }
}

TEST_CASE("RobinKmerIndex streaming", "[kmer][index]") {
    SECTION("Incremental add and finalize") {
        KmerIndexConfig config;
        config.k = 4;
        
        RobinKmerIndex<uint32_t> index(config);
        index.reserve(100);
        
        // Add sequences incrementally
        index.addSequence("ACGTACGT", 0);
        index.addSequence("TGCATGCA", 100);
        
        index.finalize();
        
        REQUIRE(index.size() > 0);
        
        // Query should work after finalize
        auto pos = index.query("ACGT");
        REQUIRE(pos != nullptr);
    }
}

TEST_CASE("Minimizer extraction", "[kmer][minimizer]") {
    SECTION("Extract minimizers from sequence") {
        auto minimizers = extractMinimizers("ACGTACGTACGTACGT", 4, 4, true);
        
        // Should have fewer minimizers than k-mers
        REQUIRE(minimizers.size() < 13);  // 16-4+1 = 13 k-mers
        REQUIRE(minimizers.size() > 0);
    }
    
    SECTION("findMinimizer") {
        auto [hash, pos] = findMinimizer("ACGTACGTACGT", 0, 4, 4);
        
        // Should find a valid minimizer in window
        REQUIRE(hash != UINT64_MAX);
        REQUIRE(pos >= 0);
        REQUIRE(pos < 8);  // Window size 4, k=4, so positions 0-7
    }
}

TEST_CASE("K-mer utilities", "[kmer][util]") {
    SECTION("extractKmers") {
        auto kmers = extractKmers("ACGTACGT", 4, true);
        
        REQUIRE(kmers.size() == 5);  // 8-4+1 = 5 k-mers
        
        // All k-mers should be valid
        for (auto kmer : kmers) {
            REQUIRE(kmer != UINT64_MAX);
        }
    }
    
    SECTION("estimateOptimalK") {
        // Human genome ~3.2B bases
        uint32_t k = estimateOptimalK(3'200'000'000ULL, 0.01);
        
        // Should be around 18-21 for human genome
        REQUIRE(k >= 15);
        REQUIRE(k <= 25);
    }
}
