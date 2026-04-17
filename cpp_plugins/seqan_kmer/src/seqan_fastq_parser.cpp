// seqan_fastq_parser.cpp - SeqAn3-based FASTQ parsing implementation

#include "seqan_fastq_parser.h"
#include <seqan3/io/sequence_file/input.hpp>
#include <seqan3/alphabet/nucleotide/dna4.hpp>
#include <seqan3/alphabet/quality/phred42.hpp>
#include <seqan3/utility/views/zip.hpp>
#include <seqan3/utility/views/chunk.hpp>

#include <fstream>
#include <chrono>
#include <execution>
#include <mutex>
#include <thread>
#include <regex>

namespace genomic {

// ============================================================================
// SeqAn3 Type Aliases
// ============================================================================

using seqan3::operator""_dna4;
using types = seqan3::type_list<std::string>;
using fields = seqan3::fields<seqan3::field::id, 
                              seqan3::field::seq, 
                              seqan3::field::qual>;

// ============================================================================
// Constructor / Destructor
// ============================================================================

SeqanFastqParser::SeqanFastqParser(const FastqParserConfig& config)
    : config_(config) {}

SeqanFastqParser::~SeqanFastqParser() {
    close();
}

// ============================================================================
// File Parsing
// ============================================================================

std::vector<FastqRead> SeqanFastqParser::parseFile(const fs::path& filepath) {
    auto start = std::chrono::steady_clock::now();
    
    std::vector<FastqRead> reads;
    reads.reserve(10000);  // Initial capacity
    
    // Open file with SeqAn3
    seqan3::sequence_file_input<fields, types> fin{filepath};
    
    // Process all records
    for (auto& record : fin) {
        if (config_.max_reads > 0 && stats_.total_reads >= config_.max_reads) {
            break;
        }
        
        FastqRead read = convertRead(record);
        
        if (read.is_valid || !config_.validate_sequences) {
            reads.push_back(std::move(read));
            updateStats(read);
        } else {
            stats_.invalid_reads++;
        }
        
        stats_.total_reads++;
    }
    
    auto end = std::chrono::steady_clock::now();
    stats_.parsing_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    finalizeStats();
    
    return reads;
}

FastqStats SeqanFastqParser::parseStreaming(const fs::path& filepath,
                                             const BatchCallback& callback) {
    auto start = std::chrono::steady_clock::now();
    
    stats_ = FastqStats{};  // Reset stats
    
    seqan3::sequence_file_input<fields, types> fin{filepath};
    
    std::vector<FastqRead> batch;
    batch.reserve(config_.batch_size);
    
    uint64_t batch_number = 0;
    
    for (auto& record : fin) {
        if (config_.max_reads > 0 && stats_.total_reads >= config_.max_reads) {
            break;
        }
        
        FastqRead read = convertRead(record);
        
        if (read.is_valid || !config_.validate_sequences) {
            batch.push_back(std::move(read));
            updateStats(batch.back());
        } else {
            stats_.invalid_reads++;
        }
        
        stats_.total_reads++;
        
        // Process batch when full
        if (batch.size() >= config_.batch_size) {
            callback(batch, batch_number++, stats_);
            batch.clear();
            batch.reserve(config_.batch_size);
        }
    }
    
    // Process remaining reads
    if (!batch.empty()) {
        callback(batch, batch_number, stats_);
    }
    
    auto end = std::chrono::steady_clock::now();
    stats_.parsing_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    finalizeStats();
    
    return stats_;
}

FastqStats SeqanFastqParser::parseParallel(const fs::path& filepath,
                                           const BatchCallback& callback,
                                           uint32_t num_threads) {
    auto start = std::chrono::steady_clock::now();
    
    if (num_threads == 0) {
        num_threads = std::thread::hardware_concurrency();
    }
    
    stats_ = FastqStats{};
    
    // Parse file into batches first
    std::vector<std::vector<FastqRead>> batches;
    {
        seqan3::sequence_file_input<fields, types> fin{filepath};
        
        std::vector<FastqRead> current_batch;
        current_batch.reserve(config_.batch_size);
        
        for (auto& record : fin) {
            if (config_.max_reads > 0 && stats_.total_reads >= config_.max_reads) {
                break;
            }
            
            FastqRead read = convertRead(record);
            
            if (read.is_valid || !config_.validate_sequences) {
                current_batch.push_back(std::move(read));
            } else {
                stats_.invalid_reads++;
            }
            
            stats_.total_reads++;
            
            if (current_batch.size() >= config_.batch_size) {
                batches.push_back(std::move(current_batch));
                current_batch.clear();
                current_batch.reserve(config_.batch_size);
            }
        }
        
        if (!current_batch.empty()) {
            batches.push_back(std::move(current_batch));
        }
    }
    
    // Process batches in parallel
    std::mutex stats_mutex;
    std::atomic<uint64_t> batch_counter{0};
    
    std::for_each(std::execution::par,
                  batches.begin(), batches.end(),
                  [&](std::vector<FastqRead>& batch) {
        uint64_t batch_num = batch_counter.fetch_add(1);
        
        // Update per-batch stats
        for (const auto& read : batch) {
            updateStats(read);
        }
        
        // Callback
        callback(batch, batch_num, stats_);
    });
    
    auto end = std::chrono::steady_clock::now();
    stats_.parsing_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    finalizeStats();
    
    return stats_;
}

// ============================================================================
// Incremental Parsing
// ============================================================================

bool SeqanFastqParser::open(const fs::path& filepath) {
    try {
        file_handle_ = std::make_unique<seqan3::sequence_file_input<fields, types>>(filepath);
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

bool SeqanFastqParser::nextRead(FastqRead& read) {
    if (!file_handle_) {
        return false;
    }
    
    try {
        auto it = file_handle_->begin();
        if (it == file_handle_->end()) {
            return false;
        }
        
        read = convertRead(*it);
        ++stats_.total_reads;
        
        if (read.is_valid) {
            updateStats(read);
            stats_.valid_reads++;
        } else {
            stats_.invalid_reads++;
        }
        
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

void SeqanFastqParser::close() {
    file_handle_.reset();
}

// ============================================================================
// Record Conversion
// ============================================================================

FastqRead SeqanFastqParser::convertRead(const auto& record) {
    FastqRead read;
    
    // Extract ID
    read.id = record.id();
    
    // Extract sequence (convert from DNA4 alphabet to string)
    auto seq_view = record.sequence();
    read.sequence.reserve(seqan3::size(seq_view));
    
    for (auto&& chr : seq_view) {
        char base = seqan3::to_char(chr);
        read.sequence.push_back(base);
    }
    
    // Extract quality
    auto qual_view = record.base_qualities();
    read.quality.reserve(seqan3::size(qual_view));
    
    for (auto&& q : qual_view) {
        char qchar = static_cast<char>(seqan3::to_rank(q) + 33);  // Phred+33
        read.quality.push_back(qchar);
    }
    
    // Compute statistics
    read.length = static_cast<uint32_t>(read.sequence.length());
    
    if (config_.compute_gc_content) {
        read.gc_content = calculateGCContent(read.sequence);
    }
    
    if (config_.compute_quality_stats && !read.quality.empty()) {
        read.mean_quality = calculateMeanQuality(read.quality);
    }
    
    // Validation
    if (config_.validate_sequences) {
        read.is_valid = validateSequence(read.sequence);
    }
    
    return read;
}

// ============================================================================
// Statistics
// ============================================================================

void SeqanFastqParser::updateStats(const FastqRead& read) {
    stats_.valid_reads++;
    stats_.total_bases += read.length;
    
    // Update length stats
    if (read.length < stats_.min_length) {
        stats_.min_length = read.length;
    }
    if (read.length > stats_.max_length) {
        stats_.max_length = read.length;
    }
    
    // Quality stats
    for (char q : read.quality) {
        uint8_t phred = static_cast<uint8_t>(q) - 33;
        if (phred >= 20) stats_.q20_bases++;
        if (phred >= 30) stats_.q30_bases++;
    }
}

void SeqanFastqParser::finalizeStats() {
    if (stats_.valid_reads > 0) {
        // Mean quality calculation
        if (stats_.q20_bases > 0) {
            stats_.mean_quality = static_cast<double>(stats_.q20_bases * 20 + stats_.q30_bases * 30) 
                                   / stats_.total_bases;
        }
        
        // Length validation
        if (stats_.min_length == UINT32_MAX) {
            stats_.min_length = 0;
        }
    }
}

// ============================================================================
// Static Methods
// ============================================================================

bool SeqanFastqParser::isValidFastq(const fs::path& filepath) {
    try {
        seqan3::sequence_file_input<fields, types> fin{filepath};
        auto it = fin.begin();
        return it != fin.end();  // At least one valid record
    } catch (const std::exception& e) {
        return false;
    }
}

bool SeqanFastqParser::isGzipped(const fs::path& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) return false;
    
    uint8_t magic[2];
    file.read(reinterpret_cast<char*>(magic), 2);
    
    return magic[0] == 0x1f && magic[1] == 0x8b;
}

bool SeqanFastqParser::isBgzf(const fs::path& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) return false;
    
    uint8_t magic[4];
    file.read(reinterpret_cast<char*>(magic), 4);
    
    // BGZF magic: 31 139 8 4 (gzip with extra field)
    return magic[0] == 0x1f && magic[1] == 0x8b && 
           magic[2] == 0x08 && magic[3] == 0x04;
}

uint8_t SeqanFastqParser::convertQuality(char quality_char, QualityEncoding encoding) {
    switch (encoding) {
        case QualityEncoding::Phred33:
            return static_cast<uint8_t>(quality_char) - 33;
        case QualityEncoding::Phred64:
            return static_cast<uint8_t>(quality_char) - 64;
        case QualityEncoding::Phred42:
            return static_cast<uint8_t>(quality_char) - 33;
        default:
            return static_cast<uint8_t>(quality_char) - 33;
    }
}

double SeqanFastqParser::calculateMeanQuality(const std::string& quality) {
    if (quality.empty()) return 0.0;
    
    double sum = 0.0;
    for (char q : quality) {
        sum += static_cast<uint8_t>(q) - 33;
    }
    
    return sum / quality.length();
}

bool SeqanFastqParser::validateSequence(const std::string& seq) {
    for (char c : seq) {
        char upper = std::toupper(c);
        if (upper != 'A' && upper != 'C' && upper != 'G' && 
            upper != 'T' && upper != 'N' && upper != 'U') {
            return false;
        }
    }
    return true;
}

double SeqanFastqParser::calculateGCContent(const std::string& seq) {
    if (seq.empty()) return 0.0;
    
    uint64_t gc_count = 0;
    for (char c : seq) {
        char upper = std::toupper(c);
        if (upper == 'G' || upper == 'C') {
            gc_count++;
        }
    }
    
    return static_cast<double>(gc_count) / seq.length() * 100.0;
}

// ============================================================================
// Utility Functions
// ============================================================================

FastqStats quickCheckFastq(const fs::path& filepath) {
    SeqanFastqParser parser;
    if (!parser.open(filepath)) {
        return FastqStats{};
    }
    
    FastqRead read;
    uint64_t count = 0;
    constexpr uint64_t MAX_SAMPLE = 1000;
    
    while (parser.nextRead(read) && count < MAX_SAMPLE) {
        count++;
    }
    
    parser.close();
    return parser.getStats();
}

// Illumina header format:
// @<instrument>:<run number>:<flowcell ID>:<lane>:<tile>:<x-pos>:<y-pos> 
//  <read>:<is filtered>:<control number>:<barcode sequence>
SampleInfo parseIlluminaHeader(const std::string& header) {
    SampleInfo info;
    
    // Regex for Illumina CASAVA 1.8+ format
    static const std::regex illumina_regex(
        R"((\S+):(\d+):(\S+):(\d+):(\d+):(\d+):(\d+)\s+(\d+):([YN]):(\d+):(\S+))"
    );
    
    std::smatch match;
    if (std::regex_search(header, match, illumina_regex)) {
        info.instrument = match[1];
        info.run_id = match[2];
        info.flowcell = match[3];
        info.lane = std::stoul(match[4]);
        info.tile = std::stoul(match[5]);
        info.x = std::stoul(match[6]);
        info.y = std::stoul(match[7]);
        info.read_number = static_cast<uint8_t>(std::stoul(match[8]));
        info.is_filtered = (match[9] == "Y");
        info.control_number = std::stoul(match[10]);
        info.barcode_sequence = match[11];
    }
    
    return info;
}

} // namespace genomic
