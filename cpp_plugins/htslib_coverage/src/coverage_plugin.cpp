#include "plugin_api.h"
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>

namespace genomic {

// Coverage data per position
struct CoverageData {
    uint32_t position;
    uint32_t coverage;
    uint32_t a_count, c_count, g_count, t_count;
    double gc_content;
};

// Coverage calculator
class CoverageCalculator {
public:
    void processSamFile(const std::string& filepath);
    void processAlignment(const std::string& rname, uint32_t pos, uint16_t flag, 
                          const std::string& cigar, const std::string& seq);
    
    std::vector<CoverageData> getCoverage() const;
    std::vector<CoverageData> getCoverageRange(uint32_t start, uint32_t end) const;
    
    // GC bias calculation
    std::map<uint32_t, double> calculateGCBias(uint32_t window_size = 100) const;
    
    // Export
    std::string exportToJson() const;
    std::string exportHistogramJson() const;
    std::string exportGCBiasJson() const;
    
    // Stats
    double getMeanCoverage() const;
    uint32_t getMaxCoverage() const;
    uint32_t getMinCoverage() const;
    
private:
    std::map<std::string, std::map<uint32_t, uint32_t>> coverage_;  // chrom -> pos -> count
    std::map<std::string, std::map<uint32_t, std::map<char, uint32_t>>> base_counts_;
    
    void parseCigar(const std::string& cigar, std::vector<std::pair<char, uint32_t>>& ops);
};

void CoverageCalculator::parseCigar(
    const std::string& cigar,
    std::vector<std::pair<char, uint32_t>>& ops
) {
    ops.clear();
    size_t i = 0;
    while (i < cigar.length()) {
        size_t num_end = i;
        while (num_end < cigar.length() && std::isdigit(cigar[num_end])) {
            ++num_end;
        }
        if (num_end < cigar.length()) {
            uint32_t len = std::stoul(cigar.substr(i, num_end - i));
            char op = cigar[num_end];
            ops.push_back({op, len});
            i = num_end + 1;
        } else {
            break;
        }
    }
}

void CoverageCalculator::processSamFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) return;
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '@') continue;  // Skip header
        
        std::istringstream iss(line);
        std::string qname, flag_str, rname, pos_str, mapq, cigar, rnext, pnext, tlen, seq;
        
        iss >> qname >> flag_str >> rname >> pos_str >> mapq >> cigar >> rnext >> pnext >> tlen >> seq;
        
        uint16_t flag = static_cast<uint16_t>(std::stoul(flag_str));
        uint32_t pos = static_cast<uint32_t>(std::stoul(pos_str));
        
        processAlignment(rname, pos, flag, cigar, seq);
    }
}

void CoverageCalculator::processAlignment(
    const std::string& rname,
    uint32_t pos,
    uint16_t flag,
    const std::string& cigar,
    const std::string& seq
) {
    // Skip unmapped
    if (flag & 0x4) return;
    
    auto& chrom_cov = coverage_[rname];
    auto& chrom_base = base_counts_[rname];
    
    std::vector<std::pair<char, uint32_t>> ops;
    parseCigar(cigar, ops);
    
    uint32_t read_pos = 0;
    uint32_t ref_pos = pos;
    
    for (const auto& [op, len] : ops) {
        switch (op) {
            case 'M':
            case '=':
            case 'X':
                // Match/mismatch - count coverage
                for (uint32_t i = 0; i < len; ++i) {
                    uint32_t p = ref_pos + i;
                    chrom_cov[p]++;
                    if (read_pos + i < seq.length()) {
                        char base = std::toupper(seq[read_pos + i]);
                        chrom_base[p][base]++;
                    }
                }
                ref_pos += len;
                read_pos += len;
                break;
            case 'I':
                // Insertion - doesn't affect reference coverage
                read_pos += len;
                break;
            case 'D':
                // Deletion - no coverage but advances reference
                ref_pos += len;
                break;
            case 'N':
                // Skip - no coverage
                ref_pos += len;
                break;
            case 'S':
            case 'H':
                // Soft/hard clip - doesn't affect alignment
                read_pos += len;
                break;
        }
    }
}

std::vector<CoverageData> CoverageCalculator::getCoverage() const {
    std::vector<CoverageData> result;
    
    for (const auto& [chrom, positions] : coverage_) {
        for (const auto& [pos, cov] : positions) {
            CoverageData data;
            data.position = pos;
            data.coverage = cov;
            
            auto it = base_counts_.find(chrom);
            if (it != base_counts_.end()) {
                auto jt = it->second.find(pos);
                if (jt != it->second.end()) {
                    data.a_count = jt->second.count('A') ? jt->second.at('A') : 0;
                    data.c_count = jt->second.count('C') ? jt->second.at('C') : 0;
                    data.g_count = jt->second.count('G') ? jt->second.at('G') : 0;
                    data.t_count = jt->second.count('T') ? jt->second.at('T') : 0;
                    
                    uint32_t gc = data.g_count + data.c_count;
                    uint32_t total = data.a_count + data.c_count + data.g_count + data.t_count;
                    data.gc_content = (total > 0) ? static_cast<double>(gc) / total : 0.0;
                }
            }
            
            result.push_back(data);
        }
    }
    
    std::sort(result.begin(), result.end(), [](const CoverageData& a, const CoverageData& b) {
        return a.position < b.position;
    });
    
    return result;
}

std::vector<CoverageData> CoverageCalculator::getCoverageRange(uint32_t start, uint32_t end) const {
    auto all = getCoverage();
    std::vector<CoverageData> result;
    
    for (const auto& data : all) {
        if (data.position >= start && data.position <= end) {
            result.push_back(data);
        }
    }
    
    return result;
}

std::map<uint32_t, double> CoverageCalculator::calculateGCBias(uint32_t window_size) const {
    std::map<uint32_t, double> result;
    
    for (const auto& [chrom, positions] : coverage_) {
        uint32_t window_start = 0;
        uint32_t window_gc = 0;
        uint32_t window_cov = 0;
        
        for (const auto& [pos, cov] : positions) {
            auto it = base_counts_.find(chrom);
            if (it != base_counts_.end()) {
                auto jt = it->second.find(pos);
                if (jt != it->second.end()) {
                    uint32_t gc = (jt->second.count('G') ? jt->second.at('G') : 0) +
                                  (jt->second.count('C') ? jt->second.at('C') : 0);
                    window_gc += gc;
                    window_cov += cov;
                }
            }
            
            if (pos - window_start >= window_size) {
                if (window_cov > 0) {
                    result[window_start] = static_cast<double>(window_gc) / window_cov;
                }
                window_start = pos;
                window_gc = 0;
                window_cov = 0;
            }
        }
    }
    
    return result;
}

std::string CoverageCalculator::exportToJson() const {
    nlohmann::json j;
    j["mean_coverage"] = getMeanCoverage();
    j["max_coverage"] = getMaxCoverage();
    j["min_coverage"] = getMinCoverage();
    
    nlohmann::json chromosomes = nlohmann::json::object();
    
    for (const auto& [chrom, positions] : coverage_) {
        nlohmann::json positions_json = nlohmann::json::array();
        
        auto it = base_counts_.find(chrom);
        
        for (const auto& [pos, cov] : positions) {
            nlohmann::json pos_obj;
            pos_obj["position"] = pos;
            pos_obj["coverage"] = cov;
            
            if (it != base_counts_.end()) {
                auto jt = it->second.find(pos);
                if (jt != it->second.end()) {
                    pos_obj["A"] = jt->second.count('A') ? jt->second.at('A') : 0;
                    pos_obj["C"] = jt->second.count('C') ? jt->second.at('C') : 0;
                    pos_obj["G"] = jt->second.count('G') ? jt->second.at('G') : 0;
                    pos_obj["T"] = jt->second.count('T') ? jt->second.at('T') : 0;
                }
            }
            
            positions_json.push_back(pos_obj);
        }
        
        chromosomes[chrom] = positions_json;
    }
    
    j["chromosomes"] = chromosomes;
    return j.dump(2);
}

std::string CoverageCalculator::exportHistogramJson() const {
    // Build coverage histogram
    std::map<uint32_t, uint32_t> histogram;
    
    for (const auto& [chrom, positions] : coverage_) {
        for (const auto& [pos, cov] : positions) {
            histogram[cov]++;
        }
    }
    
    nlohmann::json j;
    nlohmann::json bins = nlohmann::json::array();
    
    for (const auto& [cov, freq] : histogram) {
        nlohmann::json bin;
        bin["coverage"] = cov;
        bin["frequency"] = freq;
        bins.push_back(bin);
    }
    
    j["histogram"] = bins;
    j["mean_coverage"] = getMeanCoverage();
    j["max_coverage"] = getMaxCoverage();
    
    return j.dump(2);
}

std::string CoverageCalculator::exportGCBiasJson() const {
    auto gc_bias = calculateGCBias(100);
    
    nlohmann::json j;
    nlohmann::json windows = nlohmann::json::array();
    
    for (const auto& [pos, gc] : gc_bias) {
        nlohmann::json window;
        window["position"] = pos;
        window["gc_content"] = gc;
        windows.push_back(window);
    }
    
    j["gc_bias"] = windows;
    j["window_size"] = 100;
    
    return j.dump(2);
}

double CoverageCalculator::getMeanCoverage() const {
    if (coverage_.empty()) return 0.0;
    
    uint64_t total_cov = 0;
    uint64_t total_pos = 0;
    
    for (const auto& [chrom, positions] : coverage_) {
        for (const auto& [pos, cov] : positions) {
            total_cov += cov;
            total_pos++;
        }
    }
    
    return (total_pos > 0) ? static_cast<double>(total_cov) / total_pos : 0.0;
}

uint32_t CoverageCalculator::getMaxCoverage() const {
    uint32_t max_cov = 0;
    for (const auto& [chrom, positions] : coverage_) {
        for (const auto& [pos, cov] : positions) {
            max_cov = std::max(max_cov, cov);
        }
    }
    return max_cov;
}

uint32_t CoverageCalculator::getMinCoverage() const {
    uint32_t min_cov = UINT32_MAX;
    bool has_data = false;
    for (const auto& [chrom, positions] : coverage_) {
        for (const auto& [pos, cov] : positions) {
            min_cov = std::min(min_cov, cov);
            has_data = true;
        }
    }
    return has_data ? min_cov : 0;
}

// Plugin instance
struct CoverageInstance {
    CoverageCalculator calculator;
    uint32_t window_size = 100;
};

} // namespace genomic

using namespace genomic;

extern "C" {

GENOMIC_PLUGIN_API const PluginInfo* plugin_info() {
    static PluginInfo info = {
        GENOMIC_PLUGIN_API_VERSION,
        "htslib_coverage",
        "0.1.0",
        "BAM/SAM coverage analysis plugin",
        "GenomicStreamEngine",
        static_cast<PluginCapability>(
            PluginCapability::BamInput |
            PluginCapability::CoverageOutput |
            PluginCapability::StatsOutput |
            PluginCapability::JsonExport |
            PluginCapability::BinaryExport
        ),
        0, 0
    };
    return &info;
}

GENOMIC_PLUGIN_API PluginHandle plugin_create() {
    return new CoverageInstance();
}

GENOMIC_PLUGIN_API void plugin_destroy(PluginHandle handle) {
    delete static_cast<CoverageInstance*>(handle);
}

GENOMIC_PLUGIN_API ProcessResult plugin_process(PluginHandle handle, const InputData* input) {
    ProcessResult result = {0, nullptr, nullptr, 0, OutputFormat::Json};
    
    if (!handle || !input) {
        result.error_message = "Invalid input";
        return result;
    }
    
    auto* instance = static_cast<CoverageInstance*>(handle);
    
    try {
        if (input->type == InputType::Bam || input->type == InputType::Text) {
            if (input->filepath) {
                instance->calculator.processSamFile(input->filepath);
            }
        }
        
        // Determine output format based on flags
        std::string output;
        if (input->flags & 0x1) {
            output = instance->calculator.exportHistogramJson();
        } else if (input->flags & 0x2) {
            output = instance->calculator.exportGCBiasJson();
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
