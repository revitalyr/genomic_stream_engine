#include "plugin_api.h"
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <nlohmann/json.hpp>

namespace genomic {

// Alignment algorithms
enum class AlignAlgorithm {
    SmithWaterman,    // Local alignment
    NeedlemanWunsch  // Global alignment
};

// Alignment result
struct AlignmentResult {
    std::string query;
    std::string target;
    std::string cigar;
    int score;
    int query_start;
    int query_end;
    int target_start;
    int target_end;
    int matches;
    int mismatches;
    int gaps;
    AlignAlgorithm algorithm;
};

// Scoring scheme
struct ScoringScheme {
    int match = 2;
    int mismatch = -1;
    int gap_open = -2;
    int gap_extend = -1;
};

// Simple Smith-Waterman implementation
AlignmentResult smithWaterman(
    const std::string& query,
    const std::string& target,
    const ScoringScheme& scoring
) {
    AlignmentResult result;
    result.algorithm = AlignAlgorithm::SmithWaterman;
    result.query = query;
    result.target = target;
    
    int m = static_cast<int>(query.length());
    int n = static_cast<int>(target.length());
    
    // Score matrix
    std::vector<std::vector<int>> score(m + 1, std::vector<int>(n + 1, 0));
    std::vector<std::vector<char>> traceback(m + 1, std::vector<char>(n + 1, 0));
    
    int max_score = 0;
    int max_i = 0, max_j = 0;
    
    // Fill matrix
    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            int match_score = (query[i-1] == target[j-1]) ? scoring.match : scoring.mismatch;
            
            int diag = score[i-1][j-1] + match_score;
            int up = score[i-1][j] + scoring.gap_extend;
            int left = score[i][j-1] + scoring.gap_extend;
            
            score[i][j] = std::max({0, diag, up, left});
            
            if (score[i][j] == diag) traceback[i][j] = 'D';
            else if (score[i][j] == up) traceback[i][j] = 'U';
            else if (score[i][j] == left) traceback[i][j] = 'L';
            else traceback[i][j] = '0';
            
            if (score[i][j] > max_score) {
                max_score = score[i][j];
                max_i = i;
                max_j = j;
            }
        }
    }
    
    result.score = max_score;
    result.query_end = max_i;
    result.target_end = max_j;
    
    // Traceback
    int i = max_i, j = max_j;
    std::string query_aln, target_aln;
    
    while (i > 0 && j > 0 && score[i][j] > 0) {
        char dir = traceback[i][j];
        if (dir == 'D') {
            query_aln.push_back(query[i-1]);
            target_aln.push_back(target[j-1]);
            --i; --j;
        } else if (dir == 'U') {
            query_aln.push_back(query[i-1]);
            target_aln.push_back('-');
            --i;
        } else if (dir == 'L') {
            query_aln.push_back('-');
            target_aln.push_back(target[j-1]);
            --j;
        } else {
            break;
        }
    }
    
    result.query_start = i;
    result.target_start = j;
    
    std::reverse(query_aln.begin(), query_aln.end());
    std::reverse(target_aln.begin(), target_aln.end());
    
    // Generate CIGAR
    std::stringstream cigar;
    int count = 0;
    char prev_op = 0;
    result.matches = 0;
    result.mismatches = 0;
    result.gaps = 0;
    
    for (size_t k = 0; k < query_aln.length(); ++k) {
        char q = query_aln[k];
        char t = target_aln[k];
        char op;
        
        if (q == t) {
            op = 'M';
            ++result.matches;
        } else if (q == '-' || t == '-') {
            op = (q == '-') ? 'D' : 'I';
            ++result.gaps;
        } else {
            op = 'X';
            ++result.mismatches;
        }
        
        if (op == prev_op) {
            ++count;
        } else {
            if (prev_op != 0) {
                cigar << count << prev_op;
            }
            count = 1;
            prev_op = op;
        }
    }
    if (prev_op != 0) {
        cigar << count << prev_op;
    }
    
    result.cigar = cigar.str();
    
    return result;
}

// Simple Needleman-Wunsch implementation
AlignmentResult needlemanWunsch(
    const std::string& query,
    const std::string& target,
    const ScoringScheme& scoring
) {
    AlignmentResult result;
    result.algorithm = AlignAlgorithm::NeedlemanWunsch;
    result.query = query;
    result.target = target;
    
    int m = static_cast<int>(query.length());
    int n = static_cast<int>(target.length());
    
    std::vector<std::vector<int>> score(m + 1, std::vector<int>(n + 1));
    std::vector<std::vector<char>> traceback(m + 1, std::vector<char>(n + 1));
    
    // Initialize
    for (int i = 0; i <= m; ++i) {
        score[i][0] = i * scoring.gap_extend;
        traceback[i][0] = (i == 0) ? '0' : 'U';
    }
    for (int j = 0; j <= n; ++j) {
        score[0][j] = j * scoring.gap_extend;
        traceback[0][j] = (j == 0) ? '0' : 'L';
    }
    
    // Fill matrix
    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            int match_score = (query[i-1] == target[j-1]) ? scoring.match : scoring.mismatch;
            
            int diag = score[i-1][j-1] + match_score;
            int up = score[i-1][j] + scoring.gap_extend;
            int left = score[i][j-1] + scoring.gap_extend;
            
            score[i][j] = std::max({diag, up, left});
            
            if (score[i][j] == diag) traceback[i][j] = 'D';
            else if (score[i][j] == up) traceback[i][j] = 'U';
            else traceback[i][j] = 'L';
        }
    }
    
    result.score = score[m][n];
    result.query_start = 0;
    result.query_end = m;
    result.target_start = 0;
    result.target_end = n;
    
    // Traceback
    int i = m, j = n;
    std::string query_aln, target_aln;
    
    while (i > 0 || j > 0) {
        char dir = traceback[i][j];
        if (dir == 'D') {
            query_aln.push_back(query[i-1]);
            target_aln.push_back(target[j-1]);
            --i; --j;
        } else if (dir == 'U') {
            query_aln.push_back(query[i-1]);
            target_aln.push_back('-');
            --i;
        } else {
            query_aln.push_back('-');
            target_aln.push_back(target[j-1]);
            --j;
        }
    }
    
    std::reverse(query_aln.begin(), query_aln.end());
    std::reverse(target_aln.begin(), target_aln.end());
    
    // Generate CIGAR
    std::stringstream cigar;
    int count = 0;
    char prev_op = 0;
    result.matches = 0;
    result.mismatches = 0;
    result.gaps = 0;
    
    for (size_t k = 0; k < query_aln.length(); ++k) {
        char q = query_aln[k];
        char t = target_aln[k];
        char op;
        
        if (q == t) {
            op = 'M';
            ++result.matches;
        } else if (q == '-' || t == '-') {
            op = (q == '-') ? 'D' : 'I';
            ++result.gaps;
        } else {
            op = 'X';
            ++result.mismatches;
        }
        
        if (op == prev_op) {
            ++count;
        } else {
            if (prev_op != 0) {
                cigar << count << prev_op;
            }
            count = 1;
            prev_op = op;
        }
    }
    if (prev_op != 0) {
        cigar << count << prev_op;
    }
    
    result.cigar = cigar.str();
    
    return result;
}

// Plugin instance
struct AlignmentInstance {
    ScoringScheme scoring;
    AlignAlgorithm algorithm = AlignAlgorithm::SmithWaterman;
};

} // namespace genomic

using namespace genomic;

extern "C" {

GENOMIC_PLUGIN_API const PluginInfo* plugin_info() {
    static PluginInfo info = {
        GENOMIC_PLUGIN_API_VERSION,
        "seqan_alignment",
        "0.1.0",
        "Sequence alignment plugin (Smith-Waterman, Needleman-Wunsch)",
        "GenomicStreamEngine",
        static_cast<PluginCapability>(
            PluginCapability::Text |
            PluginCapability::AlignmentOutput |
            PluginCapability::JsonExport
        ),
        0, 0
    };
    return &info;
}

GENOMIC_PLUGIN_API PluginHandle plugin_create() {
    return new AlignmentInstance();
}

GENOMIC_PLUGIN_API void plugin_destroy(PluginHandle handle) {
    delete static_cast<AlignmentInstance*>(handle);
}

GENOMIC_PLUGIN_API ProcessResult plugin_process(PluginHandle handle, const InputData* input) {
    ProcessResult result = {0, nullptr, nullptr, 0, OutputFormat::Json};
    
    if (!handle || !input || !input->data) {
        result.error_message = "Invalid input";
        return result;
    }
    
    auto* instance = static_cast<AlignmentInstance*>(handle);
    
    try {
        // Parse input (format: query\ntarget)
        std::string input_str(static_cast<const char*>(input->data), input->data_size);
        
        size_t newline = input_str.find('\n');
        if (newline == std::string::npos) {
            result.error_message = "Input must contain query and target separated by newline";
            return result;
        }
        
        std::string query = input_str.substr(0, newline);
        std::string target = input_str.substr(newline + 1);
        
        // Remove any additional newlines
        target.erase(std::remove(target.begin(), target.end(), '\n'), target.end());
        target.erase(std::remove(target.begin(), target.end(), '\r'), target.end());
        
        // Perform alignment
        AlignmentResult aln;
        if (instance->algorithm == AlignAlgorithm::SmithWaterman) {
            aln = smithWaterman(query, target, instance->scoring);
        } else {
            aln = needlemanWunsch(query, target, instance->scoring);
        }
        
        // Create JSON output
        nlohmann::json j;
        j["algorithm"] = (aln.algorithm == AlignAlgorithm::SmithWaterman) ? "SmithWaterman" : "NeedlemanWunsch";
        j["query"] = aln.query;
        j["target"] = aln.target;
        j["cigar"] = aln.cigar;
        j["score"] = aln.score;
        j["query_start"] = aln.query_start;
        j["query_end"] = aln.query_end;
        j["target_start"] = aln.target_start;
        j["target_end"] = aln.target_end;
        j["matches"] = aln.matches;
        j["mismatches"] = aln.mismatches;
        j["gaps"] = aln.gaps;
        j["identity"] = static_cast<double>(aln.matches) / (aln.matches + aln.mismatches + aln.gaps);
        
        std::string output = j.dump(2);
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
