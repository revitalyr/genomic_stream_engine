#pragma once

#include <string>
#include <vector>
#include <random>
#include <filesystem>

namespace fs = std::filesystem;

namespace genomic {

// SAM/BAM flags
enum class SamFlag : uint16_t {
    Paired = 0x1,
    ProperPair = 0x2,
    Unmapped = 0x4,
    MateUnmapped = 0x8,
    Reverse = 0x10,
    MateReverse = 0x20,
    Read1 = 0x40,
    Read2 = 0x80,
    Secondary = 0x100,
    QCFail = 0x200,
    Duplicate = 0x400,
    Supplementary = 0x800
};

inline uint16_t operator|(SamFlag a, SamFlag b) {
    return static_cast<uint16_t>(a) | static_cast<uint16_t>(b);
}

inline uint16_t operator|(uint16_t a, SamFlag b) {
    return a | static_cast<uint16_t>(b);
}

// Alignment record (SAM format)
struct Alignment {
    std::string qname;
    uint16_t flag;
    std::string rname;
    uint32_t pos;  // 1-based
    uint8_t mapq;
    std::string cigar;
    std::string rnext;
    uint32_t pnext;
    int32_t tlen;
    std::string seq;
    std::string qual;
    std::string tags;
};

// BAM generator configuration
struct BamGeneratorConfig {
    size_t num_reads = 100000;
    size_t read_length = 150;
    std::string reference_name = "chr1";
    size_t reference_length = 100000000;
    double coverage = 30.0;  // Target coverage
    double error_rate = 0.001;
    double indel_rate = 0.0001;
    bool paired_end = true;
    size_t insert_size = 300;
    double insert_size_std = 50;
    uint32_t base_quality = 35;
    uint32_t seed = 42;
    double unmapped_rate = 0.01;  // 1% unmapped
    double duplicate_rate = 0.05;  // 5% duplicates
};

class BamGenerator {
public:
    explicit BamGenerator(const BamGeneratorConfig& config);
    
    // Generate alignments
    std::vector<Alignment> generateAlignments();
    
    // Generate single alignment
    Alignment generateAlignment(size_t index);
    
    // Generate paired-end alignments
    std::pair<Alignment, Alignment> generatePairedAlignment(size_t index);
    
    // Write to SAM file
    bool writeToSam(const std::filesystem::path& filepath);
    
    // Write to BAM (requires htslib)
    bool writeToBam(const std::filesystem::path& filepath);
    
    // Set reference sequence
    void setReference(const std::string& sequence);
    
    // Statistics
    struct Stats {
        size_t total_reads = 0;
        size_t mapped_reads = 0;
        size_t unmapped_reads = 0;
        size_t duplicate_reads = 0;
        size_t paired_reads = 0;
        size_t properly_paired = 0;
        double mean_coverage = 0.0;
    };
    Stats getStats() const { return stats_; }
    
private:
    BamGeneratorConfig config_;
    std::mt19937 rng_;
    Stats stats_;
    std::string reference_;
    
    std::uniform_int_distribution<uint32_t> pos_dist_;
    std::normal_distribution<double> insert_dist_;
    std::uniform_real_distribution<double> prob_dist_{0.0, 1.0};
    
    // CIGAR operations
    struct CigarOp {
        char op;
        uint32_t len;
    };
    
    std::vector<CigarOp> generateCigar(size_t read_len, bool has_errors);
    std::string cigarToString(const std::vector<CigarOp>& ops);
    
    // Sequence generation
    std::string extractSequence(uint32_t pos, size_t len);
    std::string generateReadFromRef(uint32_t pos, size_t len);
    void introduceErrors(std::string& seq, std::string& qual);
    
    // Quality generation
    std::string generateQuality(size_t len, bool has_errors);
    
    char randomBase();
    char mutate(char base);
};

// SAM utility functions
void writeSamHeader(std::ostream& out, const std::string& ref_name, size_t ref_len);
void writeAlignment(std::ostream& out, const Alignment& aln);
std::string flagToString(uint16_t flag);

} // namespace genomic
