#pragma once

#include <string>
#include <vector>
#include <random>
#include <filesystem>
#include <unordered_map>

namespace fs = std::filesystem;

namespace genomic {

// Variant types
enum class VariantType {
    Snp,
    Insertion,
    Deletion,
    Mnv,  // Multi-nucleotide variant
    Indel,
    Structural
};

// Variant record
struct Variant {
    std::string chrom;
    uint64_t pos;  // 1-based
    std::string id;
    std::string ref;
    std::string alt;
    float qual;
    std::string filter;
    std::string info;
    std::string format;
    std::vector<std::string> samples;
    VariantType type;
};

// VCF generator configuration
struct VcfGeneratorConfig {
    size_t num_variants = 10000;
    size_t num_chromosomes = 22;  // Autosomes only, or include X,Y,MT
    uint64_t chrom_length = 100000000;  // 100M bp per chrom
    double snp_rate = 0.9;  // Proportion of SNPs vs indels
    double ti_tv_ratio = 2.0;  // Transition/transversion ratio
    double heterozygosity = 0.001;  // Heterozygosity rate
    uint32_t num_samples = 1;
    uint32_t seed = 42;
    bool include_format = true;
    std::vector<std::string> chromosomes;  // If empty, use chr1-chr22
};

class VcfGenerator {
public:
    explicit VcfGenerator(const VcfGeneratorConfig& config);
    
    // Generate variants
    std::vector<Variant> generateVariants();
    
    // Generate single variant
    Variant generateVariant(uint64_t variant_index);
    
    // Write to VCF file
    bool writeToFile(const std::filesystem::path& filepath);
    
    // Write to BCF (binary VCF)
    bool writeToBcf(const std::filesystem::path& filepath);
    
    // Set reference sequence for context-aware generation
    void setReference(const std::string& chrom, const std::string& sequence);
    
    // Statistics
    struct Stats {
        size_t transitions = 0;
        size_t transversions = 0;
        size_t snps = 0;
        size_t insertions = 0;
        size_t deletions = 0;
        std::unordered_map<std::string, size_t> chrom_counts;
    };
    Stats getStats() const { return stats_; }
    
private:
    VcfGeneratorConfig config_;
    std::mt19937 rng_;
    Stats stats_;
    
    std::uniform_int_distribution<uint64_t> pos_dist_;
    std::uniform_real_distribution<double> prob_dist_{0.0, 1.0};
    
    std::unordered_map<std::string, std::string> reference_sequences_;
    
    // Internal methods
    Variant generateSNP(const std::string& chrom, uint64_t pos);
    Variant generateInsertion(const std::string& chrom, uint64_t pos);
    Variant generateDeletion(const std::string& chrom, uint64_t pos);
    char getReferenceBase(const std::string& chrom, uint64_t pos);
    char mutate(char base, bool transition);
    bool isTransition(char from, char to);
    std::string generateGenotype();
    std::string generateSampleData();
};

// Utility functions
void writeVcfHeader(std::ostream& out, const std::vector<std::string>& samples);
void writeVariant(std::ostream& out, const Variant& var);
bool validateVcf(const std::filesystem::path& filepath);

// Ti/Tv calculator
double calculateTiTvRatio(const std::vector<Variant>& variants);

} // namespace genomic
