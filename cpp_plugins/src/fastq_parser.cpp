module;

import fastq_parser;
import <stdexcept>;

module :private;

FastqParser::FastqParser(const std::string& filename)
    : file(filename)
{
    if (!file)
        throw std::runtime_error("Failed to open FASTQ file: " + filename);
}

FastqParser::~FastqParser() = default;

bool FastqParser::next(Read& read) {
    if (!std::getline(file, read.id)) return false;
    std::getline(file, read.sequence);
    std::string plus;
    std::getline(file, plus);
    std::getline(file, read.quality);
    return true;
}
