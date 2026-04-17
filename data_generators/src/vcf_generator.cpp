#include "vcf_generator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>

namespace genomic {

VcfGenerator::VcfGenerator(const VcfGeneratorConfig& config)
    : config_(config)
    , rng_(config.seed)
    , pos_dist_(1, config.chrom_length)
{
    if (config_.chromosomes.empty()) {
        config_.chromosomes.reserve(config_.num_chromosomes);
        for (size_t i = 1; i <= config_.num_chromosomes; ++i) {
            config_.chromosomes.push_back("chr" + std::to_string(i));
        }
    }
}

char VcfGenerator::getReferenceBase(const std::string& chrom, uint64_t pos) {
    auto it = reference_sequences_.find(chrom);
    if (it != reference_sequences_.end() && pos < it->second.length()) {
        return it->second[pos - 1];  // 0-based indexing
    }
    // Fallback random
    std::uniform_int_distribution<int> dist(0, 3);
    const char bases[] = {'A', 'C', 'G', 'T'};
    return bases[dist(rng_)];
}

char VcfGenerator::mutate(char base, bool transition) {
    // Transition: A<->G, C<->T
    // Transversion: other changes
    if (transition) {
        if (base == 'A') return 'G';
        if (base == 'G') return 'A';
        if (base == 'C') return 'T';
        if (base == 'T') return 'C';
    } else {
        // Random transversion
        std::uniform_int_distribution<int> dist(0, 2);
        char bases[4][3] = {
            {'C', 'G', 'T'},  // A alternatives
            {'A', 'G', 'T'},  // C alternatives
            {'A', 'C', 'T'},  // G alternatives
            {'A', 'C', 'G'}   // T alternatives
        };
        int idx = (base == 'A') ? 0 : (base == 'C') ? 1 : (base == 'G') ? 2 : 3;
        return bases[idx][dist(rng_)];
    }
    return base;
}

bool VcfGenerator::isTransition(char from, char to) {
    return (from == 'A' && to == 'G') || (from == 'G' && to == 'A') ||
           (from == 'C' && to == 'T') || (from == 'T' && to == 'C');
}

Variant VcfGenerator::generateSNP(const std::string& chrom, uint64_t pos) {
    Variant var;
    var.chrom = chrom;
    var.pos = pos;
    var.id = ".";
    var.ref = std::string(1, getReferenceBase(chrom, pos));
    
    // Determine transition vs transversion based on ti_tv_ratio
    std::bernoulli_distribution ti_dist(config_.ti_tv_ratio / (1.0 + config_.ti_tv_ratio));
    bool is_ti = ti_dist(rng_);
    var.alt = std::string(1, mutate(var.ref[0], is_ti));
    
    // Avoid same base
    while (var.alt[0] == var.ref[0]) {
        var.alt = std::string(1, mutate(var.ref[0], is_ti));
    }
    
    var.qual = static_cast<float>(30 + prob_dist_(rng_) * 30);  // 30-60
    var.filter = "PASS";
    var.type = VariantType::Snp;
    
    // INFO field
    std::stringstream info;
    info << "DP=" << static_cast<int>(10 + prob_dist_(rng_) * 90);
    if (is_ti) info << ";TSA=transition"; else info << ";TSA=transversion";
    var.info = info.str();
    
    // Update stats
    ++stats_.snps;
    ++stats_.chrom_counts[chrom];
    if (is_ti) ++stats_.transitions; else ++stats_.transversions;
    
    return var;
}

Variant VcfGenerator::generateInsertion(const std::string& chrom, uint64_t pos) {
    Variant var;
    var.chrom = chrom;
    var.pos = pos;
    var.id = ".";
    var.ref = std::string(1, getReferenceBase(chrom, pos));
    
    // Generate random insertion (1-50bp)
    std::uniform_int_distribution<int> len_dist(1, 50);
    int len = len_dist(rng_);
    
    std::string inserted;
    inserted.reserve(len);
    for (int i = 0; i < len; ++i) {
        std::uniform_int_distribution<int> base(0, 3);
        const char bases[] = {'A', 'C', 'G', 'T'};
        inserted.push_back(bases[base(rng_)]);
    }
    
    var.alt = var.ref + inserted;
    var.qual = static_cast<float>(30 + prob_dist_(rng_) * 30);
    var.filter = "PASS";
    var.type = VariantType::Insertion;
    
    var.info = "SVTYPE=INS;SVLEN=" + std::to_string(len) + ";DP=" + std::to_string(10 + static_cast<int>(prob_dist_(rng_) * 90));
    
    ++stats_.insertions;
    ++stats_.chrom_counts[chrom];
    
    return var;
}

Variant VcfGenerator::generateDeletion(const std::string& chrom, uint64_t pos) {
    Variant var;
    var.chrom = chrom;
    var.pos = pos;
    var.id = ".";
    var.ref = std::string(1, getReferenceBase(chrom, pos));
    
    // Generate random deletion (1-50bp)
    std::uniform_int_distribution<int> len_dist(1, 50);
    int len = len_dist(rng_);
    
    // Extend ref with deleted bases
    for (int i = 1; i < len; ++i) {
        var.ref.push_back(getReferenceBase(chrom, pos + i));
    }
    
    var.alt = std::string(1, var.ref[0]);
    var.qual = static_cast<float>(30 + prob_dist_(rng_) * 30);
    var.filter = "PASS";
    var.type = VariantType::Deletion;
    
    var.info = "SVTYPE=DEL;SVLEN=-" + std::to_string(len) + ";DP=" + std::to_string(10 + static_cast<int>(prob_dist_(rng_) * 90));
    
    ++stats_.deletions;
    ++stats_.chrom_counts[chrom];
    
    return var;
}

std::string VcfGenerator::generateGenotype() {
    std::bernoulli_distribution het_dist(config_.heterozygosity);
    bool is_het = het_dist(rng_);
    
    if (is_het) {
        return "0/1";
    } else {
        // Randomly choose homozygous ref or alt
        return (prob_dist_(rng_) < 0.5) ? "0/0" : "1/1";
    }
}

std::string VcfGenerator::generateSampleData() {
    std::stringstream ss;
    ss << generateGenotype();
    
    // Add depth
    ss << ":" << static_cast<int>(5 + prob_dist_(rng_) * 45);
    
    // Add GQ
    ss << ":" << static_cast<int>(20 + prob_dist_(rng_) * 40);
    
    return ss.str();
}

Variant VcfGenerator::generateVariant(uint64_t variant_index) {
    // Choose chromosome
    std::uniform_int_distribution<size_t> chrom_dist(0, config_.chromosomes.size() - 1);
    std::string chrom = config_.chromosomes[chrom_dist(rng_)];
    
    // Choose position
    uint64_t pos = pos_dist_(rng_);
    
    // Determine variant type
    bool is_snp = (prob_dist_(rng_) < config_.snp_rate);
    
    if (is_snp) {
        return generateSNP(chrom, pos);
    } else {
        // Insertion or deletion
        if (prob_dist_(rng_) < 0.5) {
            return generateInsertion(chrom, pos);
        } else {
            return generateDeletion(chrom, pos);
        }
    }
}

std::vector<Variant> VcfGenerator::generateVariants() {
    std::vector<Variant> variants;
    variants.reserve(config_.num_variants);
    
    // Use set to avoid duplicates at same position
    std::unordered_set<std::string> used_positions;
    
    for (size_t i = 0; i < config_.num_variants; ++i) {
        auto var = generateVariant(i);
        
        // Ensure unique position
        std::string key = var.chrom + ":" + std::to_string(var.pos);
        while (used_positions.count(key)) {
            var = generateVariant(i);
            key = var.chrom + ":" + std::to_string(var.pos);
        }
        used_positions.insert(key);
        
        // Generate sample data
        if (config_.include_format) {
            var.format = "GT:DP:GQ";
            for (uint32_t s = 0; s < config_.num_samples; ++s) {
                var.samples.push_back(generateSampleData());
            }
        }
        
        variants.push_back(std::move(var));
    }
    
    // Sort by chromosome and position
    std::sort(variants.begin(), variants.end(), [](const Variant& a, const Variant& b) {
        if (a.chrom != b.chrom) return a.chrom < b.chrom;
        return a.pos < b.pos;
    });
    
    return variants;
}

bool VcfGenerator::writeToFile(const fs::path& filepath) {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    auto variants = generateVariants();
    
    // Write header
    std::vector<std::string> sample_names;
    for (uint32_t i = 0; i < config_.num_samples; ++i) {
        sample_names.push_back("SAMPLE" + std::to_string(i + 1));
    }
    writeVcfHeader(file, sample_names);
    
    // Write variants
    for (const auto& var : variants) {
        writeVariant(file, var);
    }
    
    return true;
}

bool VcfGenerator::writeToBcf(const fs::path& filepath) {
    // For now, just write VCF - real BCF requires htslib
    return writeToFile(filepath.string() + ".vcf");
}

void VcfGenerator::setReference(const std::string& chrom, const std::string& sequence) {
    reference_sequences_[chrom] = sequence;
}

void writeVcfHeader(std::ostream& out, const std::vector<std::string>& samples) {
    out << "##fileformat=VCFv4.2\n";
    out << "##fileDate=20240101\n";
    out << "##source=GenomicStreamEngineGenerator\n";
    out << "##INFO=<ID=DP,Number=1,Type=Integer,Description=\"Total Depth\">\n";
    out << "##INFO=<ID=SVTYPE,Number=1,Type=String,Description=\"Type of structural variant\">\n";
    out << "##INFO=<ID=SVLEN,Number=1,Type=Integer,Description=\"Difference in length\">\n";
    out << "##INFO=<ID=TSA,Number=1,Type=String,Description=\"Type of sequence alteration\">\n";
    out << "##FORMAT=<ID=GT,Number=1,Type=String,Description=\"Genotype\">\n";
    out << "##FORMAT=<ID=DP,Number=1,Type=Integer,Description=\"Read Depth\">\n";
    out << "##FORMAT=<ID=GQ,Number=1,Type=Integer,Description=\"Genotype Quality\">\n";
    out << "#CHROM\tPOS\tID\tREF\tALT\tQUAL\tFILTER\tINFO\tFORMAT";
    
    for (const auto& sample : samples) {
        out << "\t" << sample;
    }
    out << "\n";
}

void writeVariant(std::ostream& out, const Variant& var) {
    out << var.chrom << "\t"
        << var.pos << "\t"
        << var.id << "\t"
        << var.ref << "\t"
        << var.alt << "\t"
        << std::fixed << std::setprecision(2) << var.qual << "\t"
        << var.filter << "\t"
        << var.info;
    
    if (!var.format.empty()) {
        out << "\t" << var.format;
        for (const auto& sample : var.samples) {
            out << "\t" << sample;
        }
    }
    
    out << "\n";
}

double calculateTiTvRatio(const std::vector<Variant>& variants) {
    size_t ti = 0, tv = 0;
    
    for (const auto& var : variants) {
        if (var.type == VariantType::Snp && var.ref.length() == 1 && var.alt.length() == 1) {
            if ((var.ref == "A" && var.alt == "G") || (var.ref == "G" && var.alt == "A") ||
                (var.ref == "C" && var.alt == "T") || (var.ref == "T" && var.alt == "C")) {
                ++ti;
            } else {
                ++tv;
            }
        }
    }
    
    return (tv > 0) ? static_cast<double>(ti) / tv : 0.0;
}

} // namespace genomic
