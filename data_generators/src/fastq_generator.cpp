#include "fastq_generator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <functional>

namespace genomic {

FastqGenerator::FastqGenerator(const FastqGeneratorConfig& config)
    : config_(config)
    , rng_(config.seed)
    , length_dist_(config.min_length, config.max_length)
    , quality_dist_(config.base_quality_mean, config.base_quality_std)
    , error_dist_(0.0, 1.0)
{
}

std::string FastqGenerator::generateSequence(size_t length) {
    if (custom_sequence_generator_) {
        return custom_sequence_generator_(length);
    }
    
    std::string seq;
    seq.reserve(length);
    
    for (size_t i = 0; i < length; ++i) {
        seq.push_back(randomBaseWithGCBias());
    }
    
    return seq;
}

std::string FastqGenerator::generateQuality(size_t length) {
    std::string qual;
    qual.reserve(length);
    
    for (size_t i = 0; i < length; ++i) {
        int q = static_cast<int>(quality_dist_(rng_));
        // Clamp to valid Phred range (0-93, usually 0-41)
        q = std::clamp(q, 0, 41);
        // Convert to ASCII (Phred+33)
        qual.push_back(static_cast<char>(q + 33));
    }
    
    return qual;
}

char FastqGenerator::randomBase() {
    static const char bases[] = {'A', 'C', 'G', 'T'};
    return bases[base_dist_(rng_)];
}

char FastqGenerator::randomBaseWithGCBias() {
    // GC bias: probability of G or C vs A or T
    // gc_bias = 0.5 means equal, 0.6 means 60% GC
    double gc_prob = config_.gc_bias;
    
    std::uniform_real_distribution<double> bias_dist(0.0, 1.0);
    if (bias_dist(rng_) < gc_prob) {
        // Return G or C
        return (base_dist_(rng_) % 2 == 0) ? 'G' : 'C';
    } else {
        // Return A or T
        return (base_dist_(rng_) % 2 == 0) ? 'A' : 'T';
    }
}

char FastqGenerator::complement(char base) {
    switch (base) {
        case 'A': return 'T';
        case 'T': return 'A';
        case 'C': return 'G';
        case 'G': return 'C';
        case 'N': return 'N';
        default: return 'N';
    }
}

void FastqGenerator::introduceErrors(std::string& sequence, std::string& quality) {
    size_t len = sequence.length();
    
    for (size_t i = 0; i < len; ++i) {
        // Substitution error
        if (error_dist_(rng_) < config_.snp_rate) {
            sequence[i] = randomBase();
            quality[i] = static_cast<char>(std::clamp(static_cast<int>(config_.base_quality_mean / 2), 10, 41) + 33);
            ++total_errors_;
        }
        
        // Indel error
        if (error_dist_(rng_) < config_.indel_rate) {
            if (indel_type_dist_(rng_) == 0) {
                // Deletion - mark as N with low quality
                sequence[i] = 'N';
                quality[i] = static_cast<char>(10 + 33);  // Low quality
            } else {
                // Insertion - insert random base
                if (i < len - 1) {
                    sequence.insert(i + 1, 1, randomBase());
                    quality.insert(i + 1, 1, static_cast<char>(config_.base_quality_mean + 33));
                    ++len;
                    ++total_bases_;
                }
            }
            ++total_errors_;
        }
    }
}

std::string FastqGenerator::generateInsert(size_t length) {
    // Generate a larger fragment for paired-end
    return generateSequence(length);
}

FastqRead FastqGenerator::generateRead(size_t index) {
    FastqRead read;
    
    size_t length = length_dist_(rng_);
    
    read.id = "@read_" + std::to_string(index);
    read.description = " length=" + std::to_string(length);
    read.sequence = generateSequence(length);
    read.quality = generateQuality(length);
    
    introduceErrors(read.sequence, read.quality);
    
    total_bases_ += length;
    
    return read;
}

std::vector<FastqRead> FastqGenerator::generateReads(size_t count) {
    std::vector<FastqRead> reads;
    reads.reserve(count);
    
    for (size_t i = 0; i < count; ++i) {
        reads.push_back(generateRead(i));
    }
    
    return reads;
}

bool FastqGenerator::writeToFile(const fs::path& filepath, size_t count) {
    std::ofstream file(filepath, std::ios::out);
    if (!file.is_open()) {
        return false;
    }
    
    for (size_t i = 0; i < count; ++i) {
        auto read = generateRead(i);
        file << read.id << read.description << "\n";
        file << read.sequence << "\n";
        file << "+" << "\n";
        file << read.quality << "\n";
    }
    
    return true;
}

bool FastqGenerator::writePairedFiles(
    const fs::path& filepath_r1,
    const fs::path& filepath_r2,
    size_t count
) {
    std::ofstream file_r1(filepath_r1, std::ios::out);
    std::ofstream file_r2(filepath_r2, std::ios::out);
    
    if (!file_r1.is_open() || !file_r2.is_open()) {
        return false;
    }
    
    std::normal_distribution<double> insert_dist(
        static_cast<double>(config_.insert_size),
        static_cast<double>(config_.insert_size_std)
    );
    
    for (size_t i = 0; i < count; ++i) {
        // Generate insert fragment
        int insert_len = static_cast<int>(insert_dist(rng_));
        insert_len = std::max(static_cast<int>(config_.max_length * 2), insert_len);
        
        std::string insert = generateInsert(static_cast<size_t>(insert_len));
        
        // Read 1 - forward
        size_t r1_len = std::min(length_dist_(rng_), insert.length() / 2);
        FastqRead read1;
        read1.id = "@read_" + std::to_string(i) + "/1";
        read1.description = " length=" + std::to_string(r1_len);
        read1.sequence = insert.substr(0, r1_len);
        read1.quality = generateQuality(r1_len);
        introduceErrors(read1.sequence, read1.quality);
        
        // Read 2 - reverse complement
        size_t r2_len = std::min(length_dist_(rng_), insert.length() / 2);
        FastqRead read2;
        read2.id = "@read_" + std::to_string(i) + "/2";
        read2.description = " length=" + std::to_string(r2_len);
        
        // Take from end of insert and reverse complement
        std::string r2_seq;
        size_t start_pos = insert.length() > r2_len ? insert.length() - r2_len : 0;
        for (size_t j = start_pos; j < insert.length(); ++j) {
            r2_seq.push_back(complement(insert[j]));
        }
        std::reverse(r2_seq.begin(), r2_seq.end());
        read2.sequence = r2_seq;
        read2.quality = generateQuality(r2_len);
        introduceErrors(read2.sequence, read2.quality);
        
        // Write
        file_r1 << read1.id << read1.description << "\n";
        file_r1 << read1.sequence << "\n";
        file_r1 << "+" << "\n";
        file_r1 << read1.quality << "\n";
        
        file_r2 << read2.id << read2.description << "\n";
        file_r2 << read2.sequence << "\n";
        file_r2 << "+" << "\n";
        file_r2 << read2.quality << "\n";
    }
    
    return true;
}

void FastqGenerator::setSequenceGenerator(std::function<std::string(size_t)> generator) {
    custom_sequence_generator_ = std::move(generator);
}

// Utility functions
std::string generateReferenceSequence(size_t length, double gc_content, uint32_t seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    std::uniform_int_distribution<int> base_dist(0, 3);
    
    std::string seq;
    seq.reserve(length);
    
    for (size_t i = 0; i < length; ++i) {
        bool is_gc = (dist(rng) < gc_content);
        if (is_gc) {
            seq.push_back((base_dist(rng) % 2 == 0) ? 'G' : 'C');
        } else {
            seq.push_back((base_dist(rng) % 2 == 0) ? 'A' : 'T');
        }
    }
    
    return seq;
}

std::vector<FastqRead> loadFastq(const fs::path& filepath) {
    std::vector<FastqRead> reads;
    std::ifstream file(filepath);
    
    if (!file.is_open()) {
        return reads;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] != '@') continue;
        
        FastqRead read;
        read.id = line;
        
        // Read sequence
        if (!std::getline(file, read.sequence)) break;
        
        // Read +
        if (!std::getline(file, line)) break;
        
        // Read quality
        if (!std::getline(file, read.quality)) break;
        
        reads.push_back(read);
    }
    
    return reads;
}

bool validateFastq(const fs::path& filepath) {
    auto reads = loadFastq(filepath);
    
    for (const auto& read : reads) {
        if (read.sequence.length() != read.quality.length()) {
            return false;
        }
        if (read.sequence.empty()) {
            return false;
        }
        for (char c : read.sequence) {
            if (c != 'A' && c != 'C' && c != 'G' && c != 'T' && c != 'N') {
                return false;
            }
        }
    }
    
    return true;
}

} // namespace genomic
