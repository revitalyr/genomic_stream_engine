#include "kmer_index.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <nlohmann/json.hpp>

// SeqAn3 includes (commented out if not available)
#ifdef SEQAN3_FOUND
#include <seqan3/io/sequence_file/input.hpp>
#include <seqan3/alphabet/nucleotide/dna4.hpp>
#include <seqan3/search/kmer_index/shape.hpp>
#endif

namespace genomic {

KmerIndex::KmerIndex(uint32_t k) : kmer_size_(k) {}

void KmerIndex::buildFromSequence(const std::string& sequence) {
    current_position_ = 0;
    index_.clear();
    
    if (sequence.length() < kmer_size_) {
        return;
    }
    
    // Extract k-mers
    for (size_t i = 0; i <= sequence.length() - kmer_size_; ++i) {
        std::string kmer = sequence.substr(i, kmer_size_);
        addKmer(kmer, current_position_ + i);
    }
    
    current_position_ += sequence.length();
}

void KmerIndex::buildFromSequences(const std::vector<std::string>& sequences) {
    for (const auto& seq : sequences) {
        buildFromSequence(seq);
    }
}

bool KmerIndex::buildFromFastq(const std::string& filepath) {
#ifdef SEQAN3_FOUND
    try {
        using types = seqan3::type_list<std::string>;
        using fields = seqan3::fields<seqan3::field::seq>;
        
        seqan3::sequence_file_input<types, fields> file_in(filepath);
        
        index_.clear();
        current_position_ = 0;
        
        for (auto& record : file_in) {
            std::string sequence;
            
            // Convert SeqAn3 sequence to string
            for (auto&& elem : record.sequence()) {
                char c = 'N';
                if (elem == seqan3::dna4{}.assign_char('A')) c = 'A';
                else if (elem == seqan3::dna4{}.assign_char('C')) c = 'C';
                else if (elem == seqan3::dna4{}.assign_char('G')) c = 'G';
                else if (elem == seqan3::dna4{}.assign_char('T')) c = 'T';
                sequence.push_back(c);
            }
            
            // Extract k-mers
            if (sequence.length() >= kmer_size_) {
                for (size_t i = 0; i <= sequence.length() - kmer_size_; ++i) {
                    std::string kmer = sequence.substr(i, kmer_size_);
                    addKmer(kmer, current_position_ + i);
                }
                current_position_ += sequence.length();
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        return false;
    }
#else
    // Fallback: simple FASTQ parsing
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    index_.clear();
    current_position_ = 0;
    
    std::string line;
    while (std::getline(file, line)) {
        // Skip header and quality lines
        if (line.empty() || line[0] == '@' || line[0] == '+') {
            continue;
        }
        
        // This is a sequence line
        const std::string& sequence = line;
        if (sequence.length() >= kmer_size_) {
            for (size_t i = 0; i <= sequence.length() - kmer_size_; ++i) {
                std::string kmer = sequence.substr(i, kmer_size_);
                addKmer(kmer, current_position_ + i);
            }
            current_position_ += sequence.length();
        }
    }
    
    return true;
#endif
}

uint32_t KmerIndex::query(const std::string& kmer) const {
    auto it = index_.find(kmer);
    if (it != index_.end()) {
        return it->second.count;
    }
    return 0;
}

std::vector<KmerFreq> KmerIndex::getAllKmers() const {
    std::vector<KmerFreq> result;
    result.reserve(index_.size());
    
    for (const auto& [kmer, freq] : index_) {
        result.push_back(freq);
    }
    
    // Sort by count descending
    std::sort(result.begin(), result.end(), [](const KmerFreq& a, const KmerFreq& b) {
        return a.count > b.count;
    });
    
    return result;
}

std::vector<KmerFreq> KmerIndex::getFrequentKmers(uint32_t min_count) const {
    std::vector<KmerFreq> result;
    
    for (const auto& [kmer, freq] : index_) {
        if (freq.count >= min_count) {
            result.push_back(freq);
        }
    }
    
    std::sort(result.begin(), result.end(), [](const KmerFreq& a, const KmerFreq& b) {
        return a.count > b.count;
    });
    
    return result;
}

std::string KmerIndex::exportToJson() const {
    nlohmann::json j;
    
    j["kmer_size"] = kmer_size_;
    j["unique_kmers"] = getUniqueKmerCount();
    j["total_kmers"] = getTotalKmerCount();
    
    nlohmann::json kmers = nlohmann::json::array();
    
    auto all_kmers = getAllKmers();
    for (const auto& kf : all_kmers) {
        nlohmann::json kmer_obj;
        kmer_obj["kmer"] = kf.kmer;
        kmer_obj["count"] = kf.count;
        if (!kf.positions.empty()) {
            kmer_obj["positions"] = kf.positions;
        }
        kmers.push_back(kmer_obj);
    }
    
    j["kmers"] = kmers;
    
    return j.dump(2);
}

std::string KmerIndex::exportHistogramJson() const {
    // Build frequency histogram
    std::unordered_map<uint32_t, uint32_t> histogram;
    
    for (const auto& [kmer, freq] : index_) {
        histogram[freq.count]++;
    }
    
    nlohmann::json j;
    j["kmer_size"] = kmer_size_;
    j["unique_kmers"] = getUniqueKmerCount();
    j["total_kmers"] = getTotalKmerCount();
    
    nlohmann::json bins = nlohmann::json::array();
    std::vector<uint32_t> sorted_counts;
    for (const auto& [count, freq] : histogram) {
        sorted_counts.push_back(count);
    }
    std::sort(sorted_counts.begin(), sorted_counts.end());
    
    for (uint32_t count : sorted_counts) {
        nlohmann::json bin;
        bin["count"] = count;
        bin["frequency"] = histogram[count];
        bins.push_back(bin);
    }
    
    j["histogram"] = bins;
    
    return j.dump(2);
}

size_t KmerIndex::getTotalKmerCount() const {
    size_t total = 0;
    for (const auto& [kmer, freq] : index_) {
        total += freq.count;
    }
    return total;
}

void KmerIndex::addKmer(const std::string& kmer, uint64_t position) {
    // Validate k-mer (only A, C, G, T, N)
    bool valid = true;
    for (char c : kmer) {
        c = std::toupper(c);
        if (c != 'A' && c != 'C' && c != 'G' && c != 'T' && c != 'N') {
            valid = false;
            break;
        }
    }
    
    if (!valid) return;
    
    auto& entry = index_[kmer];
    entry.kmer = kmer;
    entry.count++;
    entry.positions.push_back(position);
}

std::string KmerIndex::dna4ToString(const Dna4Vector& seq) const {
    std::string result;
    result.reserve(seq.size());
    for (const auto& base : seq) {
        result.push_back(base.to_char());
    }
    return result;
}

} // namespace genomic
