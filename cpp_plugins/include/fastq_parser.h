#pragma once

#include "genomic_data.h"
#include <string>
#include <fstream>
#include <memory>

class FastqParser {
public:
    explicit FastqParser(const std::string& filename);
    ~FastqParser();

    bool next(Read& read);
    bool is_open() const { return file.is_open(); }

private:
    std::ifstream file;
};
