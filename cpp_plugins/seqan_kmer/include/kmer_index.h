#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <cstdint>
#include <seqan3/alphabet/nucleotide/dna4.hpp>
#include <seqan3/search/kmer_index/shape.hpp>

namespace genomic {

// K-mer frequency entry
struct KmerFreq {
    std::string kmer;
    uint32_t count;
    std::vector<uint64_t> positions;
};

// Minimizer entry
struct Minimizer {
    std::string kmer;
    uint32_t window_pos;
    uint32_t kmer_pos;
};

// K-mer index using SeqAn3
class KmerIndex {
public:
    using Dna4Vector = std::vector<seqan3::dna4>;
    
    explicit KmerIndex(uint32_t k = 31);
    
    // Build index from sequence
    void buildFromSequence(const std::string& sequence);
    
    // Build index from multiple sequences
    void buildFromSequences(const std::vector<std::string>& sequences);
    
    // Build index from FASTQ file
    bool buildFromFastq(const std::string& filepath);
    
    // Query k-mer
    uint32_t query(const std::string& kmer) const;
    
    // Get all k-mers with frequency
    std::vector<KmerFreq> getAllKmers() const;
    
    // Get k-mers above threshold
    std::vector<KmerFreq> getFrequentKmers(uint32_t min_count) const;
    
    // Export to JSON
    std::string exportToJson() const;
    
    // Export histogram data
    std::string exportHistogramJson() const;
    
    // Statistics
    size_t getUniqueKmerCount() const { return index_.size(); }
    size_t getTotalKmerCount() const;
    uint32_t getKmerSize() const { return kmer_size_; }
    
private:
    uint32_t kmer_size_;
    std::unordered_map<std::string, KmerFreq> index_;
    uint64_t current_position_ = 0;
    
    void addKmer(const std::string& kmer, uint64_t position);
    std::string dna4ToString(const Dna4Vector& seq) const;
};

// Minimizer index for efficient k-mer sampling
class MinimizerIndex {
public:
    MinimizerIndex(uint32_t k = 31, uint32_t w = 11);
    
    // Build from sequence
    void buildFromSequence(const std::string& sequence);
    
    // Build from FASTQ
    bool buildFromFastq(const std::string& filepath);
    
    // Get minimizers
    std::vector<Minimizer> getMinimizers() const;
    
    // Export to JSON
    std::string exportToJson() const;
    
private:
    uint32_t kmer_size_;
    uint32_t window_size_;
    std::vector<Minimizer> minimizers_;
    
    std::string canonicalKmer(const std::string& kmer) const;
    std::string reverseComplement(const std::string& kmer) const;
};

} // namespace genomic
