// seqan_fastq_parser.cpp - SeqAn3-based FASTQ parsing implementation
// Simplified version for MSVC + C++23 compatibility

#include "seqan_fastq_parser.h"
#include <seqan3/io/sequence_file/input.hpp>

#include <fstream>
#include <chrono>
#include <execution>
#include <mutex>
#include <regex>

namespace genomic {

// ============================================================================
// Constructor / Destructor
// ============================================================================

SeqanFastqParser::SeqanFastqParser(const FastqParserConfig& config)
    : config_(config) {}

SeqanFastqParser::~SeqanFastqParser() {}

// ============================================================================
// Record Conversion Helper
// ============================================================================

template<typename RecordType>
FastqRead convertRecord(const RecordType& record, const FastqParserConfig& config) {
    FastqRead read;
    
    // Extract ID
    read.id = record.id();
    
    // Extract sequence (convert from DNA alphabet to string)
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
    
    if (config.compute_gc_content) {
        read.gc_content = calculateGCContent(read.sequence);
    }
    
    if (config.compute_quality_stats && !read.quality.empty()) {
        read.mean_quality = calculateMeanQuality(read.quality);
    }
    
    // Validation
    if (config.validate_sequences) {
        read.is_valid = validateSequence(read.sequence);
    }
    
    return read;
}

// ============================================================================
// File Parsing
// ============================================================================

std::vector<FastqRead> SeqanFastqParser::parseFile(const fs::path& filepath) {
    auto start = std::chrono::steady_clock::now();
    
    std::vector<FastqRead> reads;
    reads.reserve(10000);
    
    // Open file with SeqAn3 - use explicit template args for MSVC
    using types_t = seqan3::type_list<seqan3::format_fasta, seqan3::format_fastq>;
    using fields_t = seqan3::fields<seqan3::field::id, seqan3::field::seq, seqan3::field::qual>;
    seqan3::sequence_file_input<seqan3::sequence_file_input_default_traits_dna, fields_t, types_t> fin{filepath.string()};
    
    // Process all records using front/pop_front (MSVC compatible)
    while (!fin.empty()) {
        if (config_.max_reads > 0 && stats_.total_reads >= config_.max_reads) {
            break;
        }
        
        auto&& record = fin.front();
        FastqRead read = convertRecord(record, config_);
        
        if (read.is_valid || !config_.validate_sequences) {
            reads.push_back(std::move(read));
            updateStats(read);
        } else {
            stats_.invalid_reads++;
        }
        
        stats_.total_reads++;
        fin.pop_front();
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

    using types_t = seqan3::type_list<seqan3::format_fasta, seqan3::format_fastq>;
    using fields_t = seqan3::fields<seqan3::field::id, seqan3::field::seq, seqan3::field::qual>;
    seqan3::sequence_file_input<seqan3::sequence_file_input_default_traits_dna, fields_t, types_t> fin{filepath.string()};
    
    std::vector<FastqRead> batch;
    batch.reserve(config_.batch_size);
    
    uint64_t batch_number = 0;
    
    while (!fin.empty()) {
        if (config_.max_reads > 0 && stats_.total_reads >= config_.max_reads) {
            break;
        }
        
        auto&& record = fin.front();
        FastqRead read = convertRecord(record, config_);
        
        if (read.is_valid || !config_.validate_sequences) {
            batch.push_back(std::move(read));
            updateStats(batch.back());
        } else {
            stats_.invalid_reads++;
        }
        
        stats_.total_reads++;
        fin.pop_front();
        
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
        using types_t2 = seqan3::type_list<seqan3::format_fasta, seqan3::format_fastq>;
        using fields_t2 = seqan3::fields<seqan3::field::id, seqan3::field::seq, seqan3::field::qual>;
        seqan3::sequence_file_input<seqan3::sequence_file_input_default_traits_dna, fields_t2, types_t2> fin{filepath.string()};
        
        std::vector<FastqRead> current_batch;
        current_batch.reserve(config_.batch_size);
        
        while (!fin.empty()) {
            if (config_.max_reads > 0 && stats_.total_reads >= config_.max_reads) {
                break;
            }
            
            auto&& record = fin.front();
            FastqRead read = convertRecord(record, config_);
            
            if (read.is_valid || !config_.validate_sequences) {
                current_batch.push_back(std::move(read));
            } else {
                stats_.invalid_reads++;
            }
            
            stats_.total_reads++;
            fin.pop_front();
            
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
        
        for (const auto& read : batch) {
            updateStats(read);
        }
        
        callback(batch, batch_num, stats_);
    });
    
    auto end = std::chrono::steady_clock::now();
    stats_.parsing_time_ms = std::chrono::duration<double, std::milli>(end - start).count();
    finalizeStats();
    
    return stats_;
}

// ============================================================================
// Incremental Parsing (not supported in simplified version)
// ============================================================================

bool SeqanFastqParser::open(const fs::path& filepath) {
    (void)filepath;
    return false;
}

bool SeqanFastqParser::nextRead(FastqRead& read) {
    (void)read;
    return false;
}

void SeqanFastqParser::close() {}

// ============================================================================
// Statistics
// ============================================================================

void SeqanFastqParser::updateStats(const FastqRead& read) {
    stats_.valid_reads++;
    stats_.total_bases += read.length;
    
    if (read.length < stats_.min_length) {
        stats_.min_length = read.length;
    }
    if (read.length > stats_.max_length) {
        stats_.max_length = read.length;
    }
    
    for (char q : read.quality) {
        uint8_t phred = static_cast<uint8_t>(q) - 33;
        if (phred >= 20) stats_.q20_bases++;
        if (phred >= 30) stats_.q30_bases++;
    }
}

void SeqanFastqParser::finalizeStats() {
    if (stats_.valid_reads > 0) {
        if (stats_.q20_bases > 0) {
            stats_.mean_quality = static_cast<double>(stats_.q20_bases * 20 + stats_.q30_bases * 30) 
                                   / stats_.total_bases;
        }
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
        using types_t = seqan3::type_list<seqan3::format_fasta, seqan3::format_fastq>;
        using fields_t = seqan3::fields<seqan3::field::id, seqan3::field::seq, seqan3::field::qual>;
        seqan3::sequence_file_input<seqan3::sequence_file_input_default_traits_dna, fields_t, types_t> fin{filepath.string()};
        return !fin.empty();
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
    auto stats = parser.parseStreaming(filepath, 
        [](const std::vector<FastqRead>&, uint64_t, FastqStats&) {});
    return stats;
}

SampleInfo parseIlluminaHeader(const std::string& header) {
    SampleInfo info;
    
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
