#pragma once

#include <string>
#include <vector>
#include <random>
#include <filesystem>
#include <functional>

namespace fs = std::filesystem;

namespace genomic {

// FASTQ read entry
struct FastqRead {
    std::string id;
    std::string sequence;
    std::string quality;
    std::string description;
};

// Generator configuration
struct FastqGeneratorConfig {
    size_t num_reads = 1000;
    size_t min_length = 50;
    size_t max_length = 150;
    double gc_bias = 0.5;  // 0.0 - 1.0, 0.5 = no bias
    double snp_rate = 0.001;  // Substitution error rate
    double indel_rate = 0.0001;  // Indel error rate
    uint32_t base_quality_mean = 35;  // Phred quality mean
    uint32_t base_quality_std = 5;
    uint32_t seed = 42;
    bool paired_end = false;
    size_t insert_size = 300;  // For paired-end
    double insert_size_std = 50;
};

class FastqGenerator {
public:
    explicit FastqGenerator(const FastqGeneratorConfig& config);
    
    // Generate single read
    FastqRead generateRead(size_t index);
    
    // Generate multiple reads
    std::vector<FastqRead> generateReads(size_t count);
    
    // Generate and write to file
    bool writeToFile(const fs::path& filepath, size_t count);
    
    // Generate paired-end files
    bool writePairedFiles(
        const fs::path& filepath_r1,
        const fs::path& filepath_r2,
        size_t count
    );
    
    // Set custom sequence generator
    void setSequenceGenerator(std::function<std::string(size_t)> generator);
    
    // Getters for stats
    size_t getTotalBasesGenerated() const { return total_bases_; }
    size_t getTotalErrorsInserted() const { return total_errors_; }
    
private:
    FastqGeneratorConfig config_;
    std::mt19937 rng_;
    
    std::uniform_int_distribution<size_t> length_dist_;
    std::normal_distribution<double> quality_dist_;
    std::uniform_real_distribution<double> error_dist_;
    std::uniform_int_distribution<int> base_dist_{0, 3};
    std::uniform_int_distribution<int> indel_type_dist_{0, 1};
    
    size_t total_bases_ = 0;
    size_t total_errors_ = 0;
    
    std::function<std::string(size_t)> custom_sequence_generator_;
    
    // Internal methods
    std::string generateSequence(size_t length);
    std::string generateQuality(size_t length);
    void introduceErrors(std::string& sequence, std::string& quality);
    char randomBase();
    char randomBaseWithGCBias();
    char complement(char base);
    std::string generateInsert(size_t length);
};

// Utility functions
std::string generateReferenceSequence(size_t length, double gc_content = 0.5, uint32_t seed = 42);
std::vector<FastqRead> loadFastq(const fs::path& filepath);
bool validateFastq(const fs::path& filepath);

} // namespace genomic
