export module genomic_engine;

import genomic_data;
import fastq_parser;
import kmer_index;
import <vector>;
import <memory>;

export class GenomicEngine {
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
