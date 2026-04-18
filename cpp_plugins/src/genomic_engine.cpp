#include "genomic_engine.h"
#include <iostream>
#include <algorithm>

// Constructor implementation
GenomicEngine::GenomicEngine(size_t k) : index(k) {}

// Destructor implementation
GenomicEngine::~GenomicEngine() = default;

// Load a FASTQ file and build the k-mer index
void GenomicEngine::load_fastq(const std::string& filename) {
    // Create parser for the FASTQ file
    FastqParser parser(filename);

    Read read;
    size_t id = 0;

    // Parse each read and add to the index
    while (parser.next(read)) {
        // Move read into storage (avoids copy)
        reads.push_back(std::move(read));
        // Index the read with its ID
        index.add_read(reads.back(), id);
        ++id;
    }

    // Print statistics
    std::cout << "Loaded reads: " << reads.size() << "\n";
    std::cout << "Index size: " << index.size() << "\n";
}

// Query the index for all occurrences of a pattern
const std::vector<Match>* GenomicEngine::query(const std::string& pattern) const {
    return index.find(pattern);
}
