export module fastq_parser;

import genomic_data;
import <string>;
import <fstream>;
import <memory>;

/// @brief Streaming parser for FASTQ format genomic data files
///
/// This class provides efficient streaming parsing of FASTQ files,
/// which is the standard format for storing nucleotide sequences and quality scores.
/// The parser reads one record at a time to minimize memory usage.
export class FastqParser {
public:
    /// @brief Constructs a FastqParser and opens the specified file
    ///
    /// @param filename Path to the FASTQ file to parse
    /// @throws std::runtime_error if the file cannot be opened
    explicit FastqParser(const std::string& filename);

    /// @brief Destroys the FastqParser and closes the file
    ~FastqParser();

    /// @brief Reads the next read from the FASTQ file
    ///
    /// FASTQ format consists of 4 lines per record:
    /// 1. Read identifier (starts with '@')
    /// 2. Nucleotide sequence
    /// 3. Separator (starts with '+')
    /// 4. Quality scores
    ///
    /// @param read Reference to a Read structure to populate with the parsed data
    /// @return true if a read was successfully parsed, false if end of file
    bool next(Read& read);

    /// @brief Checks if the file is currently open
    ///
    /// @return true if the file is open and ready for reading, false otherwise
    bool is_open() const { return file.is_open(); }

private:
    /// @brief Input file stream for the FASTQ file
    std::ifstream file;
};
