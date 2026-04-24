#pragma once

#include "genomic_data.h"
#include <unordered_map>
#include <vector>
#include <string>

/**
 * @brief Hash-based k-mer index for fast pattern matching
 *
 * This class builds an index of all k-mers (substrings of length k) from
 * a set of genomic reads. The index uses a hash map to map each k-mer
 * to a list of its occurrence positions, enabling O(1) average-case
 * lookup time for pattern matching.
 *
 * Performance characteristics:
 * - Average lookup: O(1) hash table access
 * - Worst-case lookup: O(n) due to hash collisions
 * - Memory: O(m) where m is total number of k-mers
 * - Index construction: O(m) where m is total sequence length
 */
class KmerIndex {
public:
    /**
     * @brief Constructor that initializes the index with a specific k-mer size
     * @param k The length of k-mers to index (typically 5-15)
     *
     * The k-mer size affects both memory usage and specificity:
     * - Smaller k: More matches, higher memory, faster construction
     * - Larger k: Fewer matches, lower memory, more specific results
     */
    explicit KmerIndex(size_t k);

    /**
     * @brief Adds a read to the index
     * @param read The genomic read to index
     * @param read_id Unique identifier for this read
     *
     * This method extracts all k-mers from the read using a sliding window
     * and records their positions in the index.
     */
    void add_read(const Read& read, size_t read_id);

    /**
     * @brief Finds all occurrences of a pattern in the indexed data
     * @param pattern The k-mer pattern to search for
     * @return Pointer to vector of Match positions, or nullptr if not found
     *
     * The returned pointer is valid only as long as the index exists.
     * The caller must not modify the returned data.
     */
    const std::vector<Match>* find(const std::string& pattern) const;

    /**
     * @brief Returns the total number of unique k-mers in the index
     * @return Number of unique k-mers
     */
    size_t size() const;

    /**
     * @brief Returns the k-mer size used by this index
     * @return The k-mer length
     */
    size_t get_kmer_size() const { return kmer_size; }

    /**
     * @brief SIMD-accelerated pattern matching (placeholder)
     * @param haystack The text to search in
     * @param needle The pattern to search for
     * @return true if pattern is found
     *
     * This method is a placeholder for future SIMD implementation
     * using AVX2 intrinsics for accelerated pattern matching.
     */
    bool simd_match(const std::string& haystack, const std::string& needle) const;

private:
    size_t kmer_size; ///< Length of k-mers to index
    std::unordered_map<std::string, std::vector<Match>> index; ///< Hash map from k-mer to match positions
};
