export module kmer_index;

import genomic_data;
import <unordered_map>;
import <vector>;
import <string>;
import <string_view>;

/// @brief K-mer index for fast pattern matching in genomic sequences
///
/// This class builds a hash-based index of all k-mers (subsequences of length k)
/// from the loaded reads, enabling O(1) average-time pattern lookup.
/// Supports SIMD-accelerated pattern matching using AVX2 instructions.
export class KmerIndex {
public:
    /// @brief Constructs a KmerIndex with the specified k-mer size
    ///
    /// @param k The length of k-mers to index (typically 3-31)
    explicit KmerIndex(size_t k);

    /// @brief Adds a read to the index by extracting and indexing all its k-mers
    ///
    /// This method extracts all overlapping k-mers from the read sequence
    /// and adds them to the index with their positions.
    ///
    /// @param read The read to add to the index
    /// @param read_id Unique identifier for this read
    void add_read(const Read& read, size_t read_id);

    /// @brief Finds all occurrences of a pattern in the indexed reads
    ///
    /// @param pattern The pattern to search for (must match k-mer size)
    /// @return Pointer to vector of matches, or nullptr if pattern not found
    const std::vector<Match>* find(const std::string& pattern) const;

    /// @brief Returns the number of unique k-mers in the index
    ///
    /// @return The size of the index (number of unique k-mers)
    size_t size() const;

    /// @brief Returns the k-mer size used by this index
    ///
    /// @return The k-mer size
    size_t get_kmer_size() const { return kmer_size; }

    /// @brief SIMD-accelerated pattern matching using AVX2 instructions
    ///
    /// This method uses SIMD vectorization to compare multiple characters
    /// in parallel, providing significant speedup for pattern matching.
    /// Currently implemented as a placeholder for future AVX2 optimization.
    ///
    /// @param haystack The text to search in
    /// @param needle The pattern to search for
    /// @return true if pattern is found, false otherwise
    bool simd_match(const std::string_view haystack, const std::string_view needle) const;

private:
    /// @brief The length of k-mers stored in this index
    size_t kmer_size;

    /// @brief Hash map from k-mer strings to lists of match positions
    std::unordered_map<std::string, std::vector<Match>> index;
};
