export module fastq_parser;

import genomic_data;
import <string>;
import <fstream>;
import <memory>;

export class FastqParser {
public:
    explicit FastqParser(const std::string& filename);
    ~FastqParser();

    bool next(Read& read);
    bool is_open() const { return file.is_open(); }

private:
    std::ifstream file;
};
