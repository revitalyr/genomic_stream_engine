#pragma once

#include "genomic_data.h"
#include "fastq_parser.h"
#include "kmer_index.h"
#include <vector>
#include <memory>

/**
 * @brief Main genomic data processing engine
 *
 * This class orchestrates the loading of FASTQ files, indexing of k-mers,
 * and querying for pattern matches. It serves as the primary interface
 * for genomic data processing operations.
 *
 * Workflow:
 * 1. Create engine with desired k-mer size
 * 2. Load FASTQ file(s) using load_fastq()
 * 3. Query for patterns using query()
 *
 * The engine maintains ownership of all loaded reads and the k-mer index.
 */
class GenomicEngine {
public:
    /**
     * @brief Constructor that initializes the engine with a specific k-mer size
     * @param k The length of k-mers to use for indexing (typically 5-15)
     *
     * The k-mer size affects both memory usage and query specificity.
     * See KmerIndex documentation for details on k-mer size selection.
     */
    explicit GenomicEngine(size_t k);

    /**
     * @brief Destructor that cleans up resources
     */
    ~GenomicEngine();

    /**
     * @brief Loads a FASTQ file and indexes all k-mers
     * @param filename Path to the FASTQ file to load
     * @throws std::runtime_error if file cannot be opened or parsed
     *
     * This method:
     * 1. Opens and parses the FASTQ file
     * 2. Stores all reads in memory
     * 3. Extracts and indexes all k-mers from each read
     *
     * Multiple files can be loaded by calling this method repeatedly.
     */
    void load_fastq(const std::string& filename);

    /**
     * @brief Queries the index for pattern matches
     * @param pattern The k-mer pattern to search for
     * @return Pointer to vector of Match positions, or nullptr if not found
     *
     * The returned pointer is valid only as long as the engine exists.
     * The caller must not modify the returned data.
     */
    const std::vector<Match>* query(const std::string& pattern) const;

    /**
     * @brief Returns the total number of reads loaded
     * @return Number of reads in the engine
     */
    size_t get_read_count() const { return reads.size(); }

    /**
     * @brief Returns the size of the k-mer index
     * @return Number of unique k-mers in the index
     */
    size_t get_index_size() const { return index.size(); }

private:
    std::vector<Read> reads; ///< All loaded genomic reads
    KmerIndex index;         ///< K-mer index for fast pattern matching
};
