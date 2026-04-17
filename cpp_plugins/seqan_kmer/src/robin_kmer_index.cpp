// robin_kmer_index.cpp - High-performance k-mer indexing
// Uses robin_hood-style open addressing for cache efficiency

#include "robin_kmer_index.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <cstring>

namespace genomic {

// ============================================================================
// K-mer Encoding / Decoding
// ============================================================================

std::string decodeKmer(uint64_t kmer, uint32_t k) {
    std::string result;
    result.reserve(k);
    
    for (int i = k - 1; i >= 0; --i) {
        uint64_t bits = (kmer >> (i * 2)) & 3;
        switch (bits) {
            case 0: result.push_back('A'); break;
            case 1: result.push_back('C'); break;
            case 2: result.push_back('G'); break;
            case 3: result.push_back('T'); break;
        }
    }
    
    return result;
}

// ============================================================================
// Rolling Hasher
// ============================================================================

RollingKmerHasher::RollingKmerHasher(uint32_t k) 
    : k_(k), current_(0) {
    mask_ = (k >= 32) ? UINT64_MAX : ((1ULL << (2 * k)) - 1);
}

uint64_t RollingKmerHasher::init(const char* seq) {
    current_ = 0;
    for (uint32_t i = 0; i < k_; ++i) {
        uint8_t base = encodeBase(seq[i]);
        if (base > 3) {
            return UINT64_MAX;  // Invalid base
        }
        current_ = (current_ << 2) | base;
    }
    return current_;
}

uint64_t RollingKmerHasher::roll(char out_base, char in_base) {
    uint8_t out = encodeBase(out_base);
    uint8_t in = encodeBase(in_base);
    
    if (out > 3 || in > 3) {
        return UINT64_MAX;  // Invalid base
    }
    
    // Remove outgoing base and add incoming
    current_ = ((current_ << 2) & mask_) | in;
    return current_;
}

// ============================================================================
// Minimizer
// ============================================================================

std::pair<uint64_t, uint32_t> findMinimizer(
    const std::string& seq, 
    uint32_t start, 
    uint32_t k, 
    uint32_t w
) {
    uint64_t min_hash = UINT64_MAX;
    uint32_t min_pos = start;
    
    RollingKmerHasher hasher(k);
    uint64_t kmer = hasher.init(seq.c_str() + start);
    
    if (kmer == UINT64_MAX) {
        return {UINT64_MAX, start};
    }
    
    min_hash = minimizerHash(kmer);
    
    for (uint32_t i = 1; i < w && (start + i + k) <= seq.length(); ++i) {
        kmer = hasher.roll(seq[start + i - 1], seq[start + i + k - 1]);
        if (kmer == UINT64_MAX) continue;
        
        uint64_t h = minimizerHash(kmer);
        if (h < min_hash) {
            min_hash = h;
            min_pos = start + i;
        }
    }
    
    return {min_hash, min_pos};
}

// ============================================================================
// Robin Hood K-mer Index - Template Implementation
// ============================================================================

template<typename T>
RobinKmerIndex<T>::RobinKmerIndex(const KmerIndexConfig& config)
    : config_(config), capacity_(0), size_(0) {
    if (config_.reserve_size > 0) {
        reserve(config_.reserve_size);
    } else {
        // Default initial capacity
        reserve(1024);
    }
}

template<typename T>
RobinKmerIndex<T>::~RobinKmerIndex() = default;

template<typename T>
void RobinKmerIndex<T>::reserve(uint64_t expected_kmers) {
    // Reserve space for expected k-mers with load factor
    uint64_t target_capacity = static_cast<uint64_t>(
        expected_kmers / std::min(config_.load_factor, MAX_LOAD_FACTOR)
    );
    
    // Round up to next power of 2
    capacity_ = 1;
    while (capacity_ < target_capacity) {
        capacity_ <<= 1;
    }
    
    index_.clear();
    index_.resize(capacity_);
    for (auto& entry : index_) {
        entry.kmer = EMPTY_MARKER;
    }
    
    size_ = 0;
}

template<typename T>
uint64_t RobinKmerIndex<T>::hash(uint64_t kmer) const {
    // FNV-1a hash variant for good distribution
    uint64_t hash = 14695981039346656037ULL;
    hash ^= kmer;
    hash *= 1099511628211ULL;
    hash ^= kmer >> 32;
    hash *= 1099511628211ULL;
    
    // Mix bits for better distribution in power-of-2 tables
    hash ^= hash >> 33;
    hash *= 0xff51afd7ed558ccdULL;
    hash ^= hash >> 33;
    
    return hash & (capacity_ - 1);  // Fast modulo for power of 2
}

template<typename T>
void RobinKmerIndex<T>::grow() {
    // Double capacity
    uint64_t old_capacity = capacity_;
    auto old_index = std::move(index_);
    
    capacity_ *= 2;
    index_.resize(capacity_);
    for (auto& entry : index_) {
        entry.kmer = EMPTY_MARKER;
    }
    
    size_ = 0;
    
    // Rehash all entries
    for (const auto& entry : old_index) {
        if (!entry.empty()) {
            for (const auto& pos : entry.positions) {
                insertKmer(entry.kmer, pos);
            }
        }
    }
}

template<typename T>
uint64_t RobinKmerIndex<T>::findSlot(uint64_t kmer) const {
    uint64_t idx = hash(kmer);
    uint64_t probe = 0;
    
    while (probe < capacity_) {
        uint64_t slot = (idx + probe) & (capacity_ - 1);
        
        if (index_[slot].empty() || index_[slot].kmer == kmer) {
            return slot;
        }
        
        // Robin Hood: if current entry has traveled less, swap
        uint64_t existing_dist = (slot - hash(index_[slot].kmer)) & (capacity_ - 1);
        if (probe > existing_dist) {
            return slot;  // Will swap with this entry
        }
        
        probe++;
    }
    
    return capacity_;  // Not found (shouldn't happen if table not full)
}

template<typename T>
void RobinKmerIndex<T>::insertKmer(uint64_t kmer, PositionType position) {
    if (kmer == EMPTY_MARKER || kmer == UINT64_MAX) return;
    
    // Check load factor
    if (static_cast<double>(size_) / capacity_ > MAX_LOAD_FACTOR) {
        grow();
    }
    
    uint64_t slot = findSlot(kmer);
    
    if (slot >= capacity_) {
        grow();
        slot = findSlot(kmer);
    }
    
    if (index_[slot].empty()) {
        // Empty slot - insert
        index_[slot].kmer = kmer;
        index_[slot].positions.push_back(position);
        size_++;
    } else if (index_[slot].kmer == kmer) {
        // Existing k-mer - add position
        index_[slot].positions.push_back(position);
    } else {
        // Robin Hood swap
        IndexEntry new_entry;
        new_entry.kmer = kmer;
        new_entry.positions.push_back(position);
        
        std::swap(index_[slot], new_entry);
        size_++;
        
        // Reinsert displaced entry
        if (!new_entry.empty()) {
            // Find new slot for displaced entry
            uint64_t displaced_kmer = new_entry.kmer;
            for (PositionType pos : new_entry.positions) {
                insertKmer(displaced_kmer, pos);
            }
        }
    }
}

template<typename T>
void RobinKmerIndex<T>::build(const std::string& reference) {
    build(reference.c_str(), reference.length());
}

template<typename T>
void RobinKmerIndex<T>::build(const char* sequence, size_t length) {
    auto start = std::chrono::steady_clock::now();
    
    clear();
    
    // Estimate capacity
    if (length > config_.k) {
        uint64_t expected_kmers = length - config_.k + 1;
        if (config_.window_size > 0) {
            expected_kmers /= config_.window_size;
        }
        reserve(expected_kmers);
    }
    
    // Build index
    if (config_.window_size == 0) {
        // All k-mers
        RollingKmerHasher hasher(config_.k);
        
        if (length >= config_.k) {
            uint64_t kmer = hasher.init(sequence);
            if (kmer != UINT64_MAX) {
                uint64_t canonical = config_.canonical ? canonicalKmer(kmer, config_.k) : kmer;
                insertKmer(canonical, 0);
            }
            
            for (size_t i = 1; i <= length - config_.k; ++i) {
                kmer = hasher.roll(sequence[i - 1], sequence[i + config_.k - 1]);
                if (kmer != UINT64_MAX) {
                    uint64_t canonical = config_.canonical ? canonicalKmer(kmer, config_.k) : kmer;
                    insertKmer(canonical, static_cast<PositionType>(i));
                }
            }
        }
    } else {
        // Minimizers only
        for (size_t i = 0; i + config_.k + config_.window_size <= length; ++i) {
            auto [min_hash, min_pos] = findMinimizer(
                std::string(sequence + i, config_.k + config_.window_size),
                0, config_.k, config_.window_size
            );
            
            if (min_hash != UINT64_MAX) {
                insertKmer(min_hash, static_cast<PositionType>(i + min_pos));
            }
        }
    }
    
    finalize();
    
    auto end = std::chrono::steady_clock::now();
    stats_.build_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    stats_.k = config_.k;
    stats_.window_size = config_.window_size;
}

template<typename T>
void RobinKmerIndex<T>::addSequence(const std::string& sequence, PositionType offset) {
    addSequence(sequence.c_str(), sequence.length(), offset);
}

template<typename T>
void RobinKmerIndex<T>::addSequence(const char* seq, size_t length, PositionType offset) {
    RollingKmerHasher hasher(config_.k);
    
    if (length >= config_.k) {
        uint64_t kmer = hasher.init(seq);
        if (kmer != UINT64_MAX) {
            uint64_t canonical = config_.canonical ? canonicalKmer(kmer, config_.k) : kmer;
            insertKmer(canonical, offset);
        }
        
        for (size_t i = 1; i <= length - config_.k; ++i) {
            kmer = hasher.roll(seq[i - 1], seq[i + config_.k - 1]);
            if (kmer != UINT64_MAX) {
                uint64_t canonical = config_.canonical ? canonicalKmer(kmer, config_.k) : kmer;
                insertKmer(canonical, offset + static_cast<PositionType>(i));
            }
        }
    }
}

template<typename T>
void RobinKmerIndex<T>::finalize() {
    // Sort positions for each k-mer
    for (auto& entry : index_) {
        if (!entry.empty() && !entry.positions.empty()) {
            std::sort(entry.positions.begin(), entry.positions.end());
            // Remove duplicates
            auto last = std::unique(entry.positions.begin(), entry.positions.end());
            entry.positions.erase(last, entry.positions.end());
            
            stats_.total_positions += entry.positions.size();
        }
    }
    
    // Calculate stats
    stats_.unique_kmers = size_;
    stats_.total_kmers = stats_.total_positions;
    stats_.memory_bytes = capacity_ * sizeof(IndexEntry) + 
                          stats_.total_positions * sizeof(PositionType);
    stats_.load_factor = static_cast<double>(size_) / capacity_;
}

template<typename T>
const typename RobinKmerIndex<T>::PositionList* 
RobinKmerIndex<T>::query(uint64_t kmer) const {
    if (kmer == EMPTY_MARKER) return nullptr;
    
    uint64_t canonical = config_.canonical ? canonicalKmer(kmer, config_.k) : kmer;
    uint64_t slot = findSlot(canonical);
    
    if (slot < capacity_ && index_[slot].kmer == canonical) {
        return &index_[slot].positions;
    }
    
    return nullptr;
}

template<typename T>
const typename RobinKmerIndex<T>::PositionList* 
RobinKmerIndex<T>::query(const std::string& kmer_str) const {
    if (kmer_str.length() != config_.k) return nullptr;
    
    uint64_t kmer = encodeKmer(kmer_str.c_str(), config_.k);
    return query(kmer);
}

template<typename T>
bool RobinKmerIndex<T>::contains(uint64_t kmer) const {
    return query(kmer) != nullptr;
}

template<typename T>
std::vector<typename RobinKmerIndex<T>::Match> 
RobinKmerIndex<T>::findMatches(const std::string& query) const {
    std::vector<Match> matches;
    
    if (query.length() < config_.k) return matches;
    
    RollingKmerHasher hasher(config_.k);
    uint64_t kmer = hasher.init(query.c_str());
    
    if (kmer != UINT64_MAX) {
        auto positions = this->query(kmer);
        if (positions) {
            for (const auto& pos : *positions) {
                matches.push_back({pos, 0, config_.k});
            }
        }
    }
    
    for (size_t i = 1; i <= query.length() - config_.k; ++i) {
        kmer = hasher.roll(query[i - 1], query[i + config_.k - 1]);
        if (kmer != UINT64_MAX) {
            auto positions = this->query(kmer);
            if (positions) {
                for (const auto& pos : *positions) {
                    matches.push_back({pos, static_cast<PositionType>(i), config_.k});
                }
            }
        }
    }
    
    return matches;
}

template<typename T>
KmerIndexStats RobinKmerIndex<T>::getStats() const {
    return stats_;
}

template<typename T>
void RobinKmerIndex<T>::clear() {
    for (auto& entry : index_) {
        entry.kmer = EMPTY_MARKER;
        entry.positions.clear();
    }
    size_ = 0;
    stats_ = KmerIndexStats{};
}

// Explicit instantiations
template class RobinKmerIndex<uint32_t>;
template class RobinKmerIndex<uint64_t>;

// ============================================================================
// Utility Functions
// ============================================================================

std::vector<uint64_t> extractKmers(const std::string& seq, uint32_t k, bool canonical) {
    std::vector<uint64_t> kmers;
    
    if (seq.length() < k) return kmers;
    
    kmers.reserve(seq.length() - k + 1);
    
    RollingKmerHasher hasher(k);
    uint64_t kmer = hasher.init(seq.c_str());
    
    if (kmer != UINT64_MAX) {
        kmers.push_back(canonical ? canonicalKmer(kmer, k) : kmer);
    }
    
    for (size_t i = 1; i <= seq.length() - k; ++i) {
        kmer = hasher.roll(seq[i - 1], seq[i + k - 1]);
        if (kmer != UINT64_MAX) {
            kmers.push_back(canonical ? canonicalKmer(kmer, k) : kmer);
        }
    }
    
    return kmers;
}

std::vector<std::pair<uint64_t, uint32_t>> extractMinimizers(
    const std::string& seq, 
    uint32_t k, 
    uint32_t w,
    bool canonical
) {
    std::vector<std::pair<uint64_t, uint32_t>> minimizers;
    
    if (seq.length() < k + w - 1) return minimizers;
    
    minimizers.reserve(seq.length() / w);
    
    for (size_t i = 0; i + k + w <= seq.length(); i += w) {
        auto [min_hash, min_pos] = findMinimizer(seq, static_cast<uint32_t>(i), k, w);
        if (min_hash != UINT64_MAX) {
            minimizers.push_back({min_hash, static_cast<uint32_t>(i + min_pos)});
        }
    }
    
    return minimizers;
}

uint32_t estimateOptimalK(uint64_t genome_size, double collision_probability) {
    // For k-mer space 4^k, we want collision_probability < genome_size / 4^k
    // Solve for k: 4^k > genome_size / collision_probability
    // k > log4(genome_size / collision_probability)
    
    double target = static_cast<double>(genome_size) / collision_probability;
    double k = std::log(target) / std::log(4.0);
    
    return static_cast<uint32_t>(std::ceil(k));
}

} // namespace genomic
