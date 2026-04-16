export module genomic_engine;

import genomic_data;
import fastq_parser;
import kmer_index;
import <vector>;
import <memory>;

/// @brief Main engine for genomic data processing and analysis
///
/// This class orchestrates FASTQ file parsing, k-mer indexing,
/// and pattern matching queries. It provides a high-level interface
/// for loading genomic data and performing efficient pattern searches.
export class GenomicEngine {
public:
    /// @brief Constructs a GenomicEngine with the specified k-mer size
    ///
    /// @param k The k-mer size to use for indexing (typically 3-31)
    explicit GenomicEngine(size_t k);

    /// @brief Destroys the GenomicEngine and releases all resources
    ~GenomicEngine();

    /// @brief Loads a FASTQ file and builds the k-mer index
    ///
    /// This method parses the FASTQ file, stores all reads in memory,
    /// and builds a k-mer index for fast pattern matching.
    ///
    /// @param filename Path to the FASTQ file to load
    /// @throws std::runtime_error if the file cannot be opened or parsed
    void load_fastq(const std::string& filename);

    /// @brief Queries the index for all occurrences of a pattern
    ///
    /// @param pattern The pattern to search for (must match k-mer size)
    /// @return Pointer to vector of matches, or nullptr if pattern not found
    const std::vector<Match>* query(const std::string& pattern) const;

    /// @brief Returns the number of reads currently loaded
    ///
    /// @return The count of loaded reads
    size_t get_read_count() const { return reads.size(); }

    /// @brief Returns the number of unique k-mers in the index
    ///
    /// @return The size of the k-mer index
    size_t get_index_size() const { return index.size(); }

private:
    /// @brief Vector storing all loaded reads
    std::vector<Read> reads;

    /// @brief K-mer index for fast pattern matching
    KmerIndex index;
};
