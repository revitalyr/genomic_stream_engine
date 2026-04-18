// demo_simple.cpp - Simple demo for traditional FASTQ parser and k-mer index

#include <iostream>
#include <chrono>
#include <string>

#include "fastq_parser.h"
#include "kmer_index.h"
#include "genomic_engine.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <fastq_file> [k]\n"
                  << "  fastq_file: Path to FASTQ file\n"
                  << "  k: K-mer size (default: 21)\n"
                  << "\nExample: " << argv[0] << " sample.fastq 31\n";
        return 1;
    }

    std::string fastq_path = argv[1];
    size_t k = (argc >= 3) ? std::stoul(argv[2]) : 21;

    std::cout << "=== GenomicStreamEngine Simple Demo ===\n\n";
    std::cout << "File: " << fastq_path << "\n";
    std::cout << "K-mer size: " << k << "\n\n";

    // Step 1: Load FASTQ file and build k-mer index
    std::cout << "[1/2] Loading FASTQ file and building k-mer index...\n";

    GenomicEngine engine(k);

    auto start = std::chrono::steady_clock::now();
    try {
        engine.load_fastq(fastq_path);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    auto end = std::chrono::steady_clock::now();

    auto duration = std::chrono::duration<double, std::milli>(end - start).count();
    std::cout << "  Time: " << duration << " ms\n\n";

    // Step 2: Query the index
    std::cout << "[2/2] Querying k-mer index...\n";

    // Query for a pattern (e.g., "ATG")
    std::string pattern = "ATG";
    if (pattern.length() < k) {
        pattern = std::string(k - pattern.length(), 'A') + pattern;
    }

    auto query_start = std::chrono::steady_clock::now();
    const auto* matches = engine.query(pattern);
    auto query_end = std::chrono::steady_clock::now();

    auto query_duration = std::chrono::duration<double, std::micro>(query_end - query_start).count();

    std::cout << "  Query pattern: " << pattern << "\n";
    std::cout << "  Matches: " << (matches ? matches->size() : 0) << "\n";
    std::cout << "  Query time: " << query_duration << " us\n\n";

    std::cout << "=== Demo Complete ===\n";

    return 0;
}
