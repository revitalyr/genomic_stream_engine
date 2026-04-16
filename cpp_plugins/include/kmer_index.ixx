export module kmer_index;

import genomic_data;
import <unordered_map>;
import <vector>;
import <string>;
import <string_view>;

export class KmerIndex {
public:
    explicit KmerIndex(size_t k);

    void add_read(const Read& read, size_t read_id);
    const std::vector<Match>* find(const std::string& pattern) const;
    size_t size() const;
    size_t get_kmer_size() const { return kmer_size; }
    
    // SIMD-accelerated pattern matching
    bool simd_match(const std::string_view haystack, const std::string_view needle) const;

private:
    size_t kmer_size;
    std::unordered_map<std::string, std::vector<Match>> index;
};
