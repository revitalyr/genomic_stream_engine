#include "plugin_api.h"
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>

namespace genomic {

// Variant types
enum class VariantType {
    Snp,
    Insertion,
    Deletion,
    Mnv,
    Other
};

// Variant info
struct VariantInfo {
    std::string chrom;
    uint64_t pos;
    std::string ref;
    std::string alt;
    float qual;
    VariantType type;
    std::map<std::string, std::string> info_fields;
};

// Statistics calculator
class VcfStatsCalculator {
public:
    void processVcfFile(const std::string& filepath);
    
    // Stats getters
    size_t getTotalVariants() const { return variants_.size(); }
    size_t getSnpCount() const;
    size_t getInsertionCount() const;
    size_t getDeletionCount() const;
    size_t getIndelCount() const;
    
    // Ti/Tv ratio
    double getTiTvRatio() const;
    
    // Quality stats
    double getMeanQuality() const;
    double getMedianQuality() const;
    
    // Per-chromosome stats
    std::map<std::string, size_t> getChromosomeCounts() const;
    
    // Allele frequency distribution
    std::map<float, size_t> getAFDistribution() const;
    
    // Export
    std::string exportToJson() const;
    std::string exportSummaryJson() const;
    
private:
    std::vector<VariantInfo> variants_;
    
    VariantType classifyVariant(const std::string& ref, const std::string& alt) const;
    bool isTransition(const std::string& ref, const std::string& alt) const;
    void parseInfo(const std::string& info_str, std::map<std::string, std::string>& fields);
};

void VcfStatsCalculator::parseInfo(
    const std::string& info_str,
    std::map<std::string, std::string>& fields
) {
    fields.clear();
    std::istringstream iss(info_str);
    std::string pair;
    
    while (std::getline(iss, pair, ';')) {
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = pair.substr(0, eq);
            std::string val = pair.substr(eq + 1);
            fields[key] = val;
        } else {
            fields[pair] = "true";
        }
    }
}

VariantType VcfStatsCalculator::classifyVariant(const std::string& ref, const std::string& alt) const {
    if (ref.length() == 1 && alt.length() == 1) {
        return VariantType::Snp;
    } else if (ref.length() == 1 && alt.length() > 1) {
        return VariantType::Insertion;
    } else if (ref.length() > 1 && alt.length() == 1) {
        return VariantType::Deletion;
    } else if (ref.length() > 1 && alt.length() > 1) {
        return VariantType::Mnv;
    }
    return VariantType::Other;
}

bool VcfStatsCalculator::isTransition(const std::string& ref, const std::string& alt) const {
    if (ref.length() != 1 || alt.length() != 1) return false;
    
    char r = std::toupper(ref[0]);
    char a = std::toupper(alt[0]);
    
    return (r == 'A' && a == 'G') || (r == 'G' && a == 'A') ||
           (r == 'C' && a == 'T') || (r == 'T' && a == 'C');
}

void VcfStatsCalculator::processVcfFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return;
    
    variants_.clear();
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        
        std::istringstream iss(line);
        VariantInfo var;
        std::string pos_str, qual_str;
        
        iss >> var.chrom >> pos_str >> var.ref >> var.ref >> var.alt >> qual_str;
        
        // Skip extra columns to get INFO
        std::string filter, info;
        iss >> filter >> info;
        
        var.pos = std::stoull(pos_str);
        var.qual = (qual_str == ".") ? 0.0f : std::stof(qual_str);
        var.type = classifyVariant(var.ref, var.alt);
        parseInfo(info, var.info_fields);
        
        variants_.push_back(var);
    }
}

size_t VcfStatsCalculator::getSnpCount() const {
    return std::count_if(variants_.begin(), variants_.end(),
        [](const VariantInfo& v) { return v.type == VariantType::Snp; });
}

size_t VcfStatsCalculator::getInsertionCount() const {
    return std::count_if(variants_.begin(), variants_.end(),
        [](const VariantInfo& v) { return v.type == VariantType::Insertion; });
}

size_t VcfStatsCalculator::getDeletionCount() const {
    return std::count_if(variants_.begin(), variants_.end(),
        [](const VariantInfo& v) { return v.type == VariantType::Deletion; });
}

size_t VcfStatsCalculator::getIndelCount() const {
    return getInsertionCount() + getDeletionCount();
}

double VcfStatsCalculator::getTiTvRatio() const {
    size_t ti = 0, tv = 0;
    
    for (const auto& v : variants_) {
        if (v.type == VariantType::Snp) {
            if (isTransition(v.ref, v.alt)) {
                ++ti;
            } else {
                ++tv;
            }
        }
    }
    
    return (tv > 0) ? static_cast<double>(ti) / tv : 0.0;
}

double VcfStatsCalculator::getMeanQuality() const {
    if (variants_.empty()) return 0.0;
    
    double sum = 0.0;
    for (const auto& v : variants_) {
        sum += v.qual;
    }
    
    return sum / variants_.size();
}

double VcfStatsCalculator::getMedianQuality() const {
    if (variants_.empty()) return 0.0;
    
    std::vector<float> quals;
    quals.reserve(variants_.size());
    for (const auto& v : variants_) {
        quals.push_back(v.qual);
    }
    
    std::sort(quals.begin(), quals.end());
    
    size_t mid = quals.size() / 2;
    if (quals.size() % 2 == 0) {
        return (quals[mid - 1] + quals[mid]) / 2.0;
    } else {
        return quals[mid];
    }
}

std::map<std::string, size_t> VcfStatsCalculator::getChromosomeCounts() const {
    std::map<std::string, size_t> counts;
    
    for (const auto& v : variants_) {
        counts[v.chrom]++;
    }
    
    return counts;
}

std::map<float, size_t> VcfStatsCalculator::getAFDistribution() const {
    std::map<float, size_t> dist;
    
    for (const auto& v : variants_) {
        auto it = v.info_fields.find("AF");
        if (it != v.info_fields.end()) {
            float af = std::stof(it->second);
            dist[af]++;
        }
    }
    
    return dist;
}

std::string VcfStatsCalculator::exportToJson() const {
    nlohmann::json j;
    
    j["total_variants"] = getTotalVariants();
    j["snps"] = getSnpCount();
    j["insertions"] = getInsertionCount();
    j["deletions"] = getDeletionCount();
    j["indels"] = getIndelCount();
    j["ti_tv_ratio"] = getTiTvRatio();
    j["mean_quality"] = getMeanQuality();
    j["median_quality"] = getMedianQuality();
    
    auto chrom_counts = getChromosomeCounts();
    nlohmann::json chrom_json;
    for (const auto& [chrom, count] : chrom_counts) {
        chrom_json[chrom] = count;
    }
    j["chromosome_counts"] = chrom_json;
    
    auto af_dist = getAFDistribution();
    nlohmann::json af_json = nlohmann::json::array();
    for (const auto& [af, count] : af_dist) {
        nlohmann::json entry;
        entry["af"] = af;
        entry["count"] = count;
        af_json.push_back(entry);
    }
    j["allele_frequency"] = af_json;
    
    return j.dump(2);
}

std::string VcfStatsCalculator::exportSummaryJson() const {
    nlohmann::json j;
    
    j["total_variants"] = getTotalVariants();
    j["snps"] = getSnpCount();
    j["indels"] = getIndelCount();
    j["ti_tv_ratio"] = getTiTvRatio();
    j["mean_quality"] = getMeanQuality();
    
    return j.dump();
}

// Plugin instance
struct VcfStatsInstance {
    VcfStatsCalculator calculator;
};

} // namespace genomic

using namespace genomic;

extern "C" {

GENOMIC_PLUGIN_API const PluginInfo* plugin_info() {
    static PluginInfo info = {
        GENOMIC_PLUGIN_API_VERSION,
        "vcf_stats",
        "0.1.0",
        "VCF variant statistics plugin (Ti/Tv, allele frequencies, per-chrom)",
        "GenomicStreamEngine",
        static_cast<PluginCapability>(
            PluginCapability::VcfInput |
            PluginCapability::StatsOutput |
            PluginCapability::JsonExport
        ),
        0, 0
    };
    return &info;
}

GENOMIC_PLUGIN_API PluginHandle plugin_create() {
    return new VcfStatsInstance();
}

GENOMIC_PLUGIN_API void plugin_destroy(PluginHandle handle) {
    delete static_cast<VcfStatsInstance*>(handle);
}

GENOMIC_PLUGIN_API ProcessResult plugin_process(PluginHandle handle, const InputData* input) {
    ProcessResult result = {0, nullptr, nullptr, 0, OutputFormat::Json};
    
    if (!handle || !input) {
        result.error_message = "Invalid input";
        return result;
    }
    
    auto* instance = static_cast<VcfStatsInstance*>(handle);
    
    try {
        if (input->type == InputType::Vcf || input->type == InputType::Text) {
            if (input->filepath) {
                instance->calculator.processVcfFile(input->filepath);
            }
        }
        
        std::string output;
        if (input->flags & 0x1) {
            output = instance->calculator.exportSummaryJson();
        } else {
            output = instance->calculator.exportToJson();
        }
        
        char* output_data = new char[output.size() + 1];
        std::memcpy(output_data, output.c_str(), output.size() + 1);
        
        result.success = 1;
        result.output_data = output_data;
        result.output_size = output.size();
        result.format = OutputFormat::Json;
        
    } catch (const std::exception& e) {
        result.error_message = e.what();
    }
    
    return result;
}

GENOMIC_PLUGIN_API void plugin_free_result(ProcessResult* result) {
    if (result && result->output_data) {
        delete[] static_cast<const char*>(result->output_data);
        result->output_data = nullptr;
    }
}

} // extern "C"
