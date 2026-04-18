#include "fastq_parser.h"
#include <stdexcept>
#include <fstream>

// Constructor implementation
FastqParser::FastqParser(const std::string& filename)
    : file(filename)
{
    // Check if file opened successfully
    if (!file)
        throw std::runtime_error("Failed to open FASTQ file: " + filename);
}

// Destructor implementation
FastqParser::~FastqParser() = default;

// Parse the next read from the FASTQ file
// FASTQ format: 4 lines per record
// Line 1: Read identifier (starts with '@')
// Line 2: Nucleotide sequence
// Line 3: Separator (starts with '+')
// Line 4: Quality scores
bool FastqParser::next(Read& read) {
    // Read identifier line
    if (!std::getline(file, read.id)) return false;

    // Read sequence line
    std::getline(file, read.sequence);

    // Read separator line (discarded)
    std::string plus;
    std::getline(file, plus);

    // Read quality scores line
    std::getline(file, read.quality);

    return true;
}
