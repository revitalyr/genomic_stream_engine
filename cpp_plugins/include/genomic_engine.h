#pragma once

#include "genomic_data.h"
#include "fastq_parser.h"
#include "kmer_index.h"
#include <vector>
#include <memory>

class GenomicEngine {
public:
    explicit GenomicEngine(size_t k);
    ~GenomicEngine();

    void load_fastq(const std::string& filename);
    const std::vector<Match>* query(const std::string& pattern) const;
    size_t get_read_count() const { return reads.size(); }
    size_t get_index_size() const { return index.size(); }

private:
    std::vector<Read> reads;
    KmerIndex index;
};
