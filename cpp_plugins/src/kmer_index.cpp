module;

import kmer_index;
import <algorithm>;
import <execution>;
import <immintrin.h>;

module :private;

KmerIndex::KmerIndex(size_t k) : kmer_size(k) {
    // Pre-reserve buckets for better performance
    index.reserve(100000);
}

void KmerIndex::add_read(const Read& read, size_t read_id) {
    const std::string& seq = read.sequence;

    if (seq.size() < kmer_size) return;

    // Pre-allocate space for k-mers in this read
    size_t num_kmers = seq.size() - kmer_size + 1;

    for (size_t i = 0; i < num_kmers; ++i) {
        std::string_view kmer(seq.data() + i, kmer_size);
        index[std::string(kmer)].push_back({read_id, i});
    }
}

const std::vector<Match>* KmerIndex::find(const std::string& pattern) const {
    auto it = index.find(pattern);
    if (it == index.end()) return nullptr;
    return &it->second;
}

size_t KmerIndex::size() const {
    return index.size();
}

// SIMD-accelerated pattern matching (for future use with AVX2)
bool KmerIndex::simd_match(const std::string_view haystack, const std::string_view needle) const {
    if (needle.size() != kmer_size || haystack.size() < kmer_size) {
        return false;
    }

    // Simple implementation for now - can be enhanced with AVX2
    return haystack.substr(0, kmer_size) == needle;
}
