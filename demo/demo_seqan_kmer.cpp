// demo_seqan_kmer.cpp - Demo application for SeqAn3 FASTQ parser and Robin Hood k-mer index

#include <iostream>
#include <fstream>
#include <chrono>
#include <vector>
#include <string>

#include "seqan_fastq_parser.h"
#include "robin_kmer_index.h"

namespace fs = std::filesystem;
using namespace genomic;

void printUsage(const char* program) {
    std::cout << "Usage: " << program << " <fastq_file> [k]\n"
              << "  fastq_file: Path to FASTQ file\n"
              << "  k: K-mer size (default: 21)\n"
              << "\nExample: " << program << " sample.fastq 31\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    fs::path fastq_path = argv[1];
    uint8_t k = (argc >= 3) ? static_cast<uint8_t>(std::stoul(argv[2])) : 21;

    if (!fs::exists(fastq_path)) {
        std::cerr << "Error: File not found: " << fastq_path << "\n";
        return 1;
    }

    std::cout << "=== GenomicStreamEngine Demo ===\n\n";
    std::cout << "File: " << fastq_path << "\n";
    std::cout << "K-mer size: " << static_cast<int>(k) << "\n\n";

    // Step 1: Parse FASTQ file
    std::cout << "[1/3] Parsing FASTQ file...\n";
    
    FastqParserConfig config;
    config.validate_sequences = true;
    config.compute_gc_content = true;
    config.compute_quality_stats = true;
    
    SeqanFastqParser parser(config);
    
    auto parse_start = std::chrono::steady_clock::now();
    auto reads = parser.parseFile(fastq_path);
    auto parse_end = std::chrono::steady_clock::now();
    
    auto parse_ms = std::chrono::duration<double, std::milli>(parse_end - parse_start).count();
    auto stats = parser.getStats();
    
    std::cout << "  Reads parsed: " << reads.size() << "\n";
    std::cout << "  Time: " << parse_ms << " ms\n";
    std::cout << "  Throughput: " << (stats.total_bases / 1000000.0) / (parse_ms / 1000.0) << " MB/s\n\n";

    if (reads.empty()) {
        std::cerr << "Error: No valid reads found in file\n";
        return 1;
    }

    // Step 2: Build k-mer index
    std::cout << "[2/3] Building k-mer index...\n";
    
    RobinKmerIndex index(k);
    
    auto index_start = std::chrono::steady_clock::now();
    
    uint64_t total_kmers = 0;
    for (size_t i = 0; i < reads.size(); ++i) {
        auto read_kmers = extractKmers(reads[i].sequence, k);
        for (const auto& [kmer, pos] : read_kmers) {
            index.insert(kmer, static_cast<PositionType>(i), static_cast<PositionType>(pos));
            total_kmers++;
        }
    }
    
    auto index_end = std::chrono::steady_clock::now();
    auto index_ms = std::chrono::duration<double, std::milli>(index_end - index_start).count();
    
    auto index_stats = index.getStats();
    
    std::cout << "  Total k-mers: " << total_kmers << "\n";
    std::cout << "  Unique k-mers: " << index_stats.total_kmers << "\n";
    std::cout << "  Load factor: " << index_stats.load_factor << "\n";
    std::cout << "  Time: " << index_ms << " ms\n\n";

    // Step 3: Query k-mers
    std::cout << "[3/3] Querying sample k-mers...\n";
    
    // Query first k-mer from first read
    if (!reads.empty() && reads[0].sequence.length() >= k) {
        std::string first_kmer = reads[0].sequence.substr(0, k);
        uint64_t encoded = encodeKmer(first_kmer.c_str(), k);
        
        auto query_start = std::chrono::steady_clock::now();
        auto positions = index.query(encoded);
        auto query_end = std::chrono::steady_clock::now();
        
        auto query_ms = std::chrono::duration<double, std::micro>(query_end - query_start).count();
        
        std::cout << "  Query k-mer: " << first_kmer << "\n";
        std::cout << "  Encoded: 0x" << std::hex << encoded << std::dec << "\n";
        std::cout << "  Matches: " << (positions ? positions->size() : 0) << "\n";
        std::cout << "  Query time: " << query_ms << " us\n\n";
    }

    // Summary statistics
    std::cout << "=== Summary Statistics ===\n";
    std::cout << "Total reads: " << stats.total_reads << "\n";
    std::cout << "Valid reads: " << stats.valid_reads << "\n";
    std::cout << "Total bases: " << stats.total_bases << "\n";
    std::cout << "Avg read length: " << (stats.valid_reads > 0 ? stats.total_bases / stats.valid_reads : 0) << "\n";
    std::cout << "GC content: " << stats.gc_content << "%\n";
    std::cout << "Q20 bases: " << stats.q20_bases << "\n";
    std::cout << "Q30 bases: " << stats.q30_bases << "\n";
    std::cout << "\n=== Demo Complete ===\n";

    return 0;
}
