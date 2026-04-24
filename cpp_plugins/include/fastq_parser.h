#pragma once

#include "genomic_data.h"
#include <string>
#include <fstream>
#include <memory>

/**
 * @brief Streaming FASTQ file parser
 *
 * This class provides line-by-line parsing of FASTQ format files.
 * FASTQ format consists of four-line records:
 * 1. Identifier line (starts with @)
 * 2. Sequence line (nucleotides)
 * 3. Separator line (starts with +)
 * 4. Quality line (Phred scores)
 *
 * The parser reads records sequentially without loading the entire file
 * into memory, making it suitable for large genomic datasets.
 */
class FastqParser {
public:
    /**
     * @brief Constructor that opens a FASTQ file for reading
     * @param filename Path to the FASTQ file to parse
     * @throws std::runtime_error if file cannot be opened
     */
    explicit FastqParser(const std::string& filename);

    /**
     * @brief Destructor that closes the file
     */
    ~FastqParser();

    /**
     * @brief Reads the next FASTQ record from the file
     * @param read Reference to a Read structure to populate
     * @return true if a record was successfully read, false on EOF or error
     *
     * This method reads four lines from the file and populates the Read
     * structure with the identifier, sequence, and quality scores.
     */
    bool next(Read& read);

    /**
     * @brief Checks if the file is currently open
     * @return true if the file is open and ready for reading
     */
    bool is_open() const { return file.is_open(); }

private:
    std::ifstream file; ///< Input file stream for the FASTQ file
};
