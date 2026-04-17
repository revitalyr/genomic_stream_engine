#pragma once

// SeqAn3 FASTQ Parser - High-performance zero-copy parsing
// Uses SeqAn3 views for SIMD-accelerated sequence processing

#include <seqan3/io/sequence_file/input.hpp>
#include <seqan3/alphabet/nucleotide/dna4.hpp>
#include <seqan3/alphabet/quality/phred42.hpp>
#include <seqan3/core/debug_stream.hpp>

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <filesystem>

namespace fs = std::filesystem;

namespace genomic {

// Forward declarations
struct FastqRead;
struct FastqStats;

// Quality encoding types
enum class QualityEncoding {
    Phred33,  // Sanger, Illumina 1.8+
    Phred64,  // Illumina 1.5
    Phred42   // Modern Illumina
};

// Parser configuration
struct FastqParserConfig {
    QualityEncoding quality_encoding = QualityEncoding::Phred33;
    bool validate_sequences = true;      // Check for invalid bases
    bool compute_gc_content = true;       // Calculate GC% on the fly
    bool compute_quality_stats = true;   // Collect quality statistics
    size_t batch_size = 1000;           // Reads per batch for parallel processing
    size_t max_reads = 0;               // 0 = unlimited
    bool decompress_gzip = true;        // Handle .gz files
    bool decompress_bgzf = true;         // Handle .bgzf files
};

// FASTQ read record with SeqAn3 types
struct FastqRead {
    std::string id;
    std::string sequence;
    std::string quality;
    std::string comment;  // Optional header comment
    
    // Computed statistics
    double gc_content = 0.0;
    double mean_quality = 0.0;
    uint32_t length = 0;
    
    // Flags
    bool is_valid = true;
    uint32_t flags = 0;
};

// Parser statistics
struct FastqStats {
    uint64_t total_reads = 0;
    uint64_t valid_reads = 0;
    uint64_t invalid_reads = 0;
    uint64_t total_bases = 0;
    
    // Quality statistics
    double mean_quality = 0.0;
    uint64_t q20_bases = 0;  // Bases with quality >= 20
    uint64_t q30_bases = 0;  // Bases with quality >= 30
    
    // Sequence statistics
    double mean_gc_content = 0.0;
    uint32_t min_length = UINT32_MAX;
    uint32_t max_length = 0;
    
    // Timing
    double parsing_time_ms = 0.0;
};

// Batch callback type for streaming processing
typedef std::function<void(const std::vector<FastqRead>& batch, 
                           uint64_t batch_number,
                           FastqStats& stats)> BatchCallback;

// Progress callback
typedef std::function<void(uint64_t reads_processed, 
                           uint64_t total_reads_estimate,
                           const std::string& stage)> ProgressCallback;

// ============================================================================
// SeqAn3 FASTQ Parser
// ============================================================================

class SeqanFastqParser {
public:
    explicit SeqanFastqParser(const FastqParserConfig& config = {});
    ~SeqanFastqParser();
    
    // Parse entire file into memory
    std::vector<FastqRead> parseFile(const fs::path& filepath);
    
    // Streaming parse with batch callback
    FastqStats parseStreaming(const fs::path& filepath, 
                              const BatchCallback& callback);
    
    // Parallel parse using parallel_for
    FastqStats parseParallel(const fs::path& filepath,
                             const BatchCallback& callback,
                             uint32_t num_threads = 0);  // 0 = auto
    
    // Single-read parsing for custom loops
    bool open(const fs::path& filepath);
    bool nextRead(FastqRead& read);
    void close();
    
    // Get statistics
    const FastqStats& getStats() const { return stats_; }
    
    // Validation
    static bool isValidFastq(const fs::path& filepath);
    static bool isGzipped(const fs::path& filepath);
    static bool isBgzf(const fs::path& filepath);
    
private:
    FastqParserConfig config_;
    FastqStats stats_;
    
    // SeqAn3 file handle
    std::unique_ptr<seqan3::sequence_file_input<>> file_handle_;
    
    // Internal parsing methods
    FastqRead convertRead(const auto& seqan_record);
    void updateStats(const FastqRead& read);
    void finalizeStats();
    
    // Quality conversion
    static uint8_t convertQuality(char quality_char, QualityEncoding encoding);
    static double calculateMeanQuality(const std::string& quality);
    
    // Validation
    static bool validateSequence(const std::string& seq);
    static double calculateGCContent(const std::string& seq);
};

// ============================================================================
// Utility Functions
// ============================================================================

// Quick check FASTQ format without full parse
FastqStats quickCheckFastq(const fs::path& filepath);

// Extract sample information from FASTQ header
struct SampleInfo {
    std::string instrument;
    std::string run_id;
    std::string flowcell;
    uint32_t lane = 0;
    uint32_t tile = 0;
    uint32_t x = 0;
    uint32_t y = 0;
    bool is_paired = false;
    uint8_t read_number = 0;
    bool is_filtered = false;
    uint32_t control_number = 0;
    std::string barcode_sequence;
};

SampleInfo parseIlluminaHeader(const std::string& header);

// Batch processing helper for parallel execution
template<typename Func>
void processBatchesParallel(const fs::path& filepath,
                            const FastqParserConfig& config,
                            Func&& processor,
                            uint32_t num_threads = 0);

} // namespace genomic
