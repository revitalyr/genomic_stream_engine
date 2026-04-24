#pragma once

#include <string>
#include <cstddef>

/**
 * @brief Represents a single genomic read from FASTQ format
 *
 * This structure stores the three components of a FASTQ record:
 * - Identifier line (starting with @)
 * - Sequence line (nucleotide bases)
 * - Quality line (Phred quality scores)
 */
struct Read {
    std::string id;       ///< Read identifier (FASTQ header without @)
    std::string sequence; ///< Nucleotide sequence (A, C, G, T, N)
    std::string quality;  ///< Phred quality scores corresponding to sequence
};

/**
 * @brief Represents a pattern match location
 *
 * This structure stores the position where a k-mer pattern was found
 * in the indexed data.
 */
struct Match {
    size_t read_id;   ///< Index of the read containing the match
    size_t position;  ///< Position within the read where the match starts
};
