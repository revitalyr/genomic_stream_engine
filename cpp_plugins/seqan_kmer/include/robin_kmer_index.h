#pragma once

// Robin Hood K-mer Index - High-performance k-mer indexing
// Uses robin_hood::unordered_map for fast lookups with small memory footprint
// Supports minimizers for efficient storage

#include <vector>
#include <string>
#include <cstdint>
#include <memory>
#include <functional>
#include <filesystem>

namespace fs = std::filesystem;

namespace genomic {

// ============================================================================
// K-mer Encoding
// ============================================================================

// Encode k-mer (k <= 32) to 64-bit integer
// A=00, C=01, G=10, T=11
inline uint64_t encodeKmer(const char* seq, uint32_t k) {
    uint64_t kmer = 0;
    for (uint32_t i = 0; i < k; ++i) {
        kmer <<= 2;
        switch (seq[i]) {
            case 'A': case 'a': kmer |= 0; break;
            case 'C': case 'c': kmer |= 1; break;
            case 'G': case 'g': kmer |= 2; break;
            case 'T': case 't': case 'U': case 'u': kmer |= 3; break;
            default: return UINT64_MAX;  // Invalid k-mer
        }
    }
    return kmer;
}

inline uint64_t encodeKmer(const std::string& seq, uint32_t start, uint32_t k) {
    return encodeKmer(seq.c_str() + start, k);
}

// Decode 64-bit k-mer back to string
std::string decodeKmer(uint64_t kmer, uint32_t k);

// Reverse complement k-mer
inline uint64_t reverseComplement(uint64_t kmer, uint32_t k) {
    uint64_t rc = 0;
    for (uint32_t i = 0; i < k; ++i) {
        rc <<= 2;
        rc |= (kmer & 3) ^ 3;  // Complement: 0<->3, 1<->2
        kmer >>= 2;
    }
    return rc;
}

// Get canonical k-mer (smaller of k-mer and its reverse complement)
inline uint64_t canonicalKmer(uint64_t kmer, uint32_t k) {
    uint64_t rc = reverseComplement(kmer, k);
    return (kmer < rc) ? kmer : rc;
}

// ============================================================================
// Rolling Hash for Streaming
// ============================================================================

class RollingKmerHasher {
public:
    explicit RollingKmerHasher(uint32_t k);
    
    // Initialize with first k-mer
    uint64_t init(const char* seq);
    
    // Roll forward: remove first base, add new base
    uint64_t roll(char out_base, char in_base);
    
    // Get current k-mer
    uint64_t current() const { return current_; }
    
private:
    uint32_t k_;
    uint64_t mask_;  // Mask to keep only 2*k bits
    uint64_t current_;
    
    static inline uint8_t encodeBase(char base) {
        switch (base) {
            case 'A': case 'a': return 0;
            case 'C': case 'c': return 1;
            case 'G': case 'g': return 2;
            case 'T': case 't': case 'U': case 'u': return 3;
            default: return 4;  // Invalid
        }
    }
};

// ============================================================================
// Minimizer
// ============================================================================

// Compute minimizer hash using XOR shifting
inline uint64_t minimizerHash(uint64_t kmer) {
    // Simple but effective hash for k-mers
    kmer ^= kmer >> 33;
    kmer *= 0xff51afd7ed558ccdULL;
    kmer ^= kmer >> 33;
    kmer *= 0xc4ceb9fe1a85ec53ULL;
    kmer ^= kmer >> 33;
    return kmer;
}

// Find minimizer in window of w consecutive k-mers
// Returns (minimizer_hash, position)
std::pair<uint64_t, uint32_t> findMinimizer(
    const std::string& seq, 
    uint32_t start, 
    uint32_t k, 
    uint32_t w
);

// ============================================================================
// Index Configuration
// ============================================================================

struct KmerIndexConfig {
    uint32_t k = 21;                    // K-mer size
    uint32_t window_size = 0;          // 0 = use all k-mers, >0 = use minimizers
    bool canonical = true;             // Store canonical k-mers
    bool store_positions = true;       // Store positions in reference
    double load_factor = 0.7;          // Hash table load factor
    uint64_t reserve_size = 0;         // Pre-allocate for expected k-mer count
};

// Index statistics
struct KmerIndexStats {
    uint64_t total_kmers = 0;
    uint64_t unique_kmers = 0;
    uint64_t total_positions = 0;
    uint64_t memory_bytes = 0;
    double build_time_ms = 0.0;
    double load_factor = 0.0;
    uint32_t k = 0;
    uint32_t window_size = 0;
};

// ============================================================================
// Robin Hood K-mer Index
// ============================================================================

template<typename T = uint32_t>
class RobinKmerIndex {
public:
    using PositionType = T;
    using PositionList = std::vector<PositionType>;
    
    explicit RobinKmerIndex(const KmerIndexConfig& config = {});
    ~RobinKmerIndex();
    
    // Build index from sequence
    void build(const std::string& reference);
    void build(const char* sequence, size_t length);
    
    // Add k-mers from sequence incrementally
    void addSequence(const std::string& sequence, PositionType offset = 0);
    void addSequence(const char* seq, size_t length, PositionType offset);
    
    // Finalize (shrink hash table, sort positions)
    void finalize();
    
    // Query single k-mer
    const PositionList* query(uint64_t kmer) const;
    const PositionList* query(const std::string& kmer_str) const;
    bool contains(uint64_t kmer) const;
    
    // Query multiple k-mers
    std::vector<PositionList> queryBatch(const std::vector<uint64_t>& kmers) const;
    
    // Find matches in query sequence
    struct Match {
        PositionType ref_pos;
        PositionType query_pos;
        uint32_t length;  // Match length
    };
    
    std::vector<Match> findMatches(const std::string& query) const;
    
    // Statistics
    KmerIndexStats getStats() const;
    size_t size() const { return index_.size(); }
    bool empty() const { return index_.empty(); }
    
    // Serialization
    bool save(const fs::path& filepath) const;
    bool load(const fs::path& filepath);
    
    // Clear
    void clear();
    
    // Reserve capacity
    void reserve(uint64_t expected_kmers);
    
private:
    KmerIndexConfig config_;
    KmerIndexStats stats_;
    
    // Robin Hood hash table: kmer -> positions
    // Using open-addressing for cache efficiency
    struct IndexEntry {
        uint64_t kmer;
        PositionList positions;
        
        bool empty() const { return kmer == UINT64_MAX; }
    };
    
    std::vector<IndexEntry> index_;
    uint64_t capacity_ = 0;
    uint64_t size_ = 0;
    
    // Private methods
    uint64_t findSlot(uint64_t kmer) const;
    void insertKmer(uint64_t kmer, PositionType position);
    void grow();
    uint64_t hash(uint64_t kmer) const;
    
    static constexpr uint64_t EMPTY_MARKER = UINT64_MAX;
    static constexpr double MAX_LOAD_FACTOR = 0.85;
};

// ============================================================================
// Minimizer Index (sparse k-mer index)
// ============================================================================

template<typename T = uint32_t>
class MinimizerIndex {
public:
    using PositionType = T;
    
    explicit MinimizerIndex(uint32_t k = 21, uint32_t w = 11);
    
    void build(const std::string& reference);
    
    std::vector<PositionType> query(const std::string& kmer_str) const;
    
    // Find approximate matches using minimizers
    struct SketchMatch {
        PositionType ref_pos;
        uint32_t minimizer_matches;
        double jaccard_estimate;
    };
    
    std::vector<SketchMatch> sketchMatch(const std::string& query) const;
    
    KmerIndexStats getStats() const { return stats_; }
    
private:
    uint32_t k_;
    uint32_t w_;
    KmerIndexStats stats_;
    
    // Minimizer -> positions
    std::unordered_map<uint64_t, std::vector<PositionType>> minimizer_map_;
    
    uint64_t computeMinimizer(const std::string& seq, uint32_t pos) const;
};

// ============================================================================
// Utility Functions
// ============================================================================

// Extract all k-mers from sequence
std::vector<uint64_t> extractKmers(const std::string& seq, uint32_t k, bool canonical = true);

// Extract minimizers from sequence
std::vector<std::pair<uint64_t, uint32_t>> extractMinimizers(
    const std::string& seq, 
    uint32_t k, 
    uint32_t w,
    bool canonical = true
);

// Estimate optimal k for given genome size
uint32_t estimateOptimalK(uint64_t genome_size, double collision_probability = 0.01);

} // namespace genomic
