export module genomic_data;

import <string>;
import <cstddef>;

/// @brief Represents a single genomic read from a FASTQ file
///
/// This structure stores the three main components of a FASTQ record:
/// the read identifier, the nucleotide sequence, and the quality scores.
export struct Read {
    /// @brief Read identifier from the FASTQ file (typically starts with '@')
    std::string id;

    /// @brief Nucleotide sequence (A, C, G, T, or N for unknown)
    std::string sequence;

    /// @brief Phred quality scores for each base in the sequence
    std::string quality;
};

/// @brief Represents a pattern match in a genomic read
///
/// This structure stores the location where a pattern was found,
/// including which read contains the match and the position within that read.
export struct Match {
    /// @brief Index of the read containing the match
    size_t read_id;

    /// @brief Position (0-based) where the pattern starts in the read
    size_t position;
};
