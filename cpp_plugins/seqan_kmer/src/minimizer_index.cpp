#include "kmer_index.h"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

namespace genomic {

MinimizerIndex::MinimizerIndex(uint32_t k, uint32_t w) 
    : kmer_size_(k), window_size_(w) {}

std::string MinimizerIndex::reverseComplement(const std::string& kmer) const {
    std::string result;
    result.reserve(kmer.size());
    
    for (auto it = kmer.rbegin(); it != kmer.rend(); ++it) {
        switch (std::toupper(*it)) {
            case 'A': result.push_back('T'); break;
            case 'T': result.push_back('A'); break;
            case 'C': result.push_back('G'); break;
            case 'G': result.push_back('C'); break;
            default: result.push_back('N'); break;
        }
    }
    
    return result;
}

std::string MinimizerIndex::canonicalKmer(const std::string& kmer) const {
    std::string rc = reverseComplement(kmer);
    return (kmer < rc) ? kmer : rc;
}

void MinimizerIndex::buildFromSequence(const std::string& sequence) {
    minimizers_.clear();
    
    if (sequence.length() < kmer_size_ + window_size_ - 1) {
        return;
    }
    
    // Slide window and find minimizers
    for (size_t window_start = 0; 
         window_start <= sequence.length() - (kmer_size_ + window_size_ - 1); 
         ++window_start) {
        
        std::string min_kmer;
        size_t min_kmer_pos = 0;
        bool first = true;
        
        // Find minimum k-mer in this window
        for (uint32_t i = 0; i < window_size_; ++i) {
            size_t kmer_start = window_start + i;
            std::string kmer = sequence.substr(kmer_start, kmer_size_);
            std::string canonical = canonicalKmer(kmer);
            
            if (first || canonical < min_kmer) {
                min_kmer = canonical;
                min_kmer_pos = kmer_start;
                first = false;
            }
        }
        
        // Add minimizer
        Minimizer min;
        min.kmer = min_kmer;
        min.window_pos = static_cast<uint32_t>(window_start);
        min.kmer_pos = static_cast<uint32_t>(min_kmer_pos);
        minimizers_.push_back(min);
    }
}

bool MinimizerIndex::buildFromFastq(const std::string& filepath) {
    // Simple FASTQ parsing
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    minimizers_.clear();
    
    std::string line;
    uint32_t seq_count = 0;
    
    while (std::getline(file, line)) {
        // Skip header
        if (line.empty() || line[0] == '@') continue;
        
        // Sequence line
        const std::string& sequence = line;
        buildFromSequence(sequence);
        
        // Skip + and quality
        std::getline(file, line);  // +
        std::getline(file, line);  // quality
        
        seq_count++;
    }
    
    return true;
}

std::vector<Minimizer> MinimizerIndex::getMinimizers() const {
    return minimizers_;
}

std::string MinimizerIndex::exportToJson() const {
    nlohmann::json j;
    
    j["kmer_size"] = kmer_size_;
    j["window_size"] = window_size_;
    j["total_minimizers"] = minimizers_.size();
    
    nlohmann::json mins = nlohmann::json::array();
    
    for (const auto& min : minimizers_) {
        nlohmann::json min_obj;
        min_obj["kmer"] = min.kmer;
        min_obj["window_pos"] = min.window_pos;
        min_obj["kmer_pos"] = min.kmer_pos;
        mins.push_back(min_obj);
    }
    
    j["minimizers"] = mins;
    
    return j.dump(2);
}

} // namespace genomic
