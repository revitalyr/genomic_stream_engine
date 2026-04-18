#include "kmer_index.h"
#include <algorithm>
#include <execution>
#include <immintrin.h>

// Constructor implementation
KmerIndex::KmerIndex(size_t k) : kmer_size(k) {
    // Pre-reserve buckets for better performance
    // Reduces hash map rehashing overhead
    index.reserve(100000);
}

// Add a read to the index by extracting all overlapping k-mers
void KmerIndex::add_read(const Read& read, size_t read_id) {
    const std::string& seq = read.sequence;

    // Skip reads shorter than k-mer size
    if (seq.size() < kmer_size) return;

    // Calculate number of overlapping k-mers in this read
    size_t num_kmers = seq.size() - kmer_size + 1;

    // Extract each k-mer and add to index
    for (size_t i = 0; i < num_kmers; ++i) {
        std::string_view kmer(seq.data() + i, kmer_size);
        index[std::string(kmer)].push_back({read_id, i});
    }
}

// Find all occurrences of a pattern in the index
const std::vector<Match>* KmerIndex::find(const std::string& pattern) const {
    auto it = index.find(pattern);
    if (it == index.end()) return nullptr;
    return &it->second;
}

// Return the number of unique k-mers in the index
size_t KmerIndex::size() const {
    return index.size();
}

// SIMD-accelerated pattern matching (placeholder for AVX2 implementation)
// TODO: Implement AVX2 vectorized comparison for better performance
bool KmerIndex::simd_match(const std::string_view haystack, const std::string_view needle) const {
    // Validate input sizes
    if (needle.size() != kmer_size || haystack.size() < kmer_size) {
        return false;
    }

    // Simple implementation for now - can be enhanced with AVX2
    // Future implementation should use _mm256_cmpeq_epi8 for parallel comparison
    return haystack.substr(0, kmer_size) == needle;
}
