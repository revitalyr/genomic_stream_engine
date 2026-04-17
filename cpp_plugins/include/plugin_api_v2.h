#pragma once

// Enhanced Plugin API v2 - Type-safe FFI with PluginContext
// This version maintains C ABI compatibility while adding:
// - PluginContext for logging, memory allocation
// - plugin_init / plugin_shutdown lifecycle hooks
// - Version negotiation
// - Better error handling

#include <cstdint>
#include <cstddef>

// Windows DLL export/import macros
#ifdef _WIN32
    #ifdef GENOMIC_PLUGIN_EXPORTS
        #define GENOMIC_PLUGIN_API __declspec(dllexport)
    #else
        #define GENOMIC_PLUGIN_API __declspec(dllimport)
    #endif
#else
    #define GENOMIC_PLUGIN_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Version and Compatibility
// ============================================================================

#define GENOMIC_PLUGIN_API_VERSION 2
#define GENOMIC_PLUGIN_API_VERSION_MAJOR 2
#define GENOMIC_PLUGIN_API_VERSION_MINOR 0

// Version negotiation result
enum class VersionCompat : int32_t {
    Compatible = 0,       // Perfect match
    ForwardCompat = 1,    // Plugin newer, backward compatible
    BackwardCompat = 2,   // Host newer, forward compatible
    Incompatible = -1    // Cannot work together
};

// ============================================================================
// Type-Safe Opaque Handles
// ============================================================================

// Plugin instance handle - type-safe, cannot be confused with void*
struct PluginInstance;
using PluginHandle = PluginInstance*;

// Context handle for host-provided services
struct HostContext;
using ContextHandle = HostContext*;

// Memory pool handle for efficient allocations
struct MemoryPool;
using PoolHandle = MemoryPool*;

// ============================================================================
// PluginContext - Host-Provided Services
// ============================================================================

// Log levels
enum class LogLevel : int32_t {
    Trace = 0,
    Debug = 1,
    Info = 2,
    Warning = 3,
    Error = 4,
    Fatal = 5
};

// Memory allocation flags
enum class AllocFlags : uint32_t {
    Default = 0,
    Zeroed = 1 << 0,      // Zero-initialize memory
    Aligned = 1 << 1,     // Request aligned memory
    Pinned = 1 << 2,      // Page-pinned for DMA/GPU
    Pool = 1 << 3         // Use memory pool allocator
};

// Function pointer types for context callbacks
typedef void (*LogFunc)(ContextHandle ctx, LogLevel level, const char* message);
typedef void* (*AllocFunc)(ContextHandle ctx, size_t size, AllocFlags flags);
typedef void* (*ReallocFunc)(ContextHandle ctx, void* ptr, size_t new_size);
typedef void (*FreeFunc)(ContextHandle ctx, void* ptr);
typedef void* (*PoolAllocFunc)(PoolHandle pool, size_t size);
typedef void (*PoolFreeFunc)(PoolHandle pool, void* ptr);

// Progress callback for long operations
typedef void (*ProgressFunc)(ContextHandle ctx, int32_t percent, const char* stage);

// Thread pool task submission
typedef void (*ParallelForFunc)(ContextHandle ctx, 
                                 int32_t start, int32_t end,
                                 void (*task)(int32_t index, void* user_data),
                                 void* user_data);

// PluginContext v2 - comprehensive host services
struct PluginContextV2 {
    // Context identification
    const char* host_name;
    uint32_t host_version_major;
    uint32_t host_version_minor;
    
    // User data pointer (for Rust FFI, etc.)
    void* user_data;
    
    // Logging
    LogFunc log;
    
    // Memory management
    AllocFunc alloc;
    ReallocFunc realloc;
    FreeFunc free;
    
    // Memory pools (optional, may be null)
    PoolHandle (*create_pool)(ContextHandle ctx, size_t block_size);
    void (*destroy_pool)(ContextHandle ctx, PoolHandle pool);
    PoolAllocFunc pool_alloc;
    PoolFreeFunc pool_free;
    
    // Progress reporting
    ProgressFunc progress;
    
    // Parallel execution
    ParallelForFunc parallel_for;
    int32_t (*get_thread_count)(ContextHandle ctx);
    
    // Configuration access
    const char* (*get_config)(ContextHandle ctx, const char* key);
    int32_t (*set_config)(ContextHandle ctx, const char* key, const char* value);
    
    // Temporary file management
    const char* (*temp_file)(ContextHandle ctx, const char* prefix);
    void (*temp_cleanup)(ContextHandle ctx, const char* path);
};

using PluginContext = PluginContextV2;

// ============================================================================
// Plugin Capabilities (Enhanced)
// ============================================================================

enum class PluginCapability : uint64_t {
    None = 0,
    
    // Input formats
    FastqInput = 1ULL << 0,
    FastaInput = 1ULL << 1,
    BamInput = 1ULL << 2,
    CramInput = 1ULL << 3,
    VcfInput = 1ULL << 4,
    BcfInput = 1ULL << 5,
    GffInput = 1ULL << 6,
    BedInput = 1ULL << 7,
    
    // Output formats
    KmerOutput = 1ULL << 8,
    AlignmentOutput = 1ULL << 9,
    CoverageOutput = 1ULL << 10,
    VariantOutput = 1ULL << 11,
    StatsOutput = 1ULL << 12,
    
    // Export formats
    JsonExport = 1ULL << 16,
    BinaryExport = 1ULL << 17,
    CsvExport = 1ULL << 18,
    TsvExport = 1ULL << 19,
    SamExport = 1ULL << 20,
    BamExport = 1ULL << 21,
    VcfExport = 1ULL << 22,
    
    // Features
    Streaming = 1ULL << 32,
    Parallel = 1ULL << 33,
    GpuAccelerated = 1ULL << 34,
    Lossless = 1ULL << 35,
    Lossy = 1ULL << 36,
    
    All = 0xFFFFFFFFFFFFFFFFULL
};

inline PluginCapability operator|(PluginCapability a, PluginCapability b) {
    return static_cast<PluginCapability>(
        static_cast<uint64_t>(a) | static_cast<uint64_t>(b)
    );
}

inline bool hasCapability(PluginCapability flags, PluginCapability cap) {
    return (static_cast<uint64_t>(flags) & static_cast<uint64_t>(cap)) != 0;
}

// ============================================================================
// Plugin Information v2
// ============================================================================

struct PluginInfoV2 {
    // API version
    uint32_t api_version;
    
    // Plugin identification
    const char* name;
    const char* version;
    const char* description;
    const char* author;
    const char* license;
    const char* url;  // Documentation/website
    
    // Capabilities
    PluginCapability capabilities;
    
    // Constraints
    uint32_t min_kmer_size;
    uint32_t max_kmer_size;
    uint64_t max_memory_mb;  // Memory limit hint
    uint32_t recommended_threads;
    
    // ABI compatibility
    const char* abi_signature;  // Compiler/architecture fingerprint
};

using PluginInfo = PluginInfoV2;

// ============================================================================
// Input/Output Types (Enhanced)
// ============================================================================

enum class InputType : uint32_t {
    Unknown = 0,
    Fastq,
    Fasta,
    Bam,
    Cram,
    Vcf,
    Bcf,
    Gff,
    Bed,
    Sam,
    Text,
    Binary,
    Json,
    Stream  // Real-time streaming input
};

enum class OutputFormat : uint32_t {
    Default = 0,
    Json,
    Binary,
    Text,
    Csv,
    Tsv,
    Sam,
    Bam,
    Vcf,
    Fastq,
    Fasta
};

// ============================================================================
// Enhanced Input Data
// ============================================================================

struct InputDataV2 {
    InputType type;
    const char* filepath;
    const void* data;
    size_t data_size;
    
    // k-mer parameters
    uint32_t kmer_size;
    uint32_t window_size;  // For minimizers
    
    // Alignment parameters
    const char* reference_path;
    uint32_t match_score;
    uint32_t mismatch_penalty;
    uint32_t gap_open;
    uint32_t gap_extend;
    
    // General flags
    uint32_t flags;
    
    // Streaming callback (for real-time data)
    size_t (*stream_read)(void* buffer, size_t size, void* user_data);
    void* stream_user_data;
};

using InputData = InputDataV2;

// Input flags
enum class InputFlags : uint32_t {
    None = 0,
    PairedEnd = 1 << 0,
    Interleaved = 1 << 1,
    Gzipped = 1 << 2,
    Bgzipped = 1 << 3,
    Streaming = 1 << 4,
    VerifyChecksum = 1 << 5
};

// ============================================================================
// Enhanced Processing Result
// ============================================================================

// Error codes
enum class ErrorCode : int32_t {
    Success = 0,
    Unknown = -1,
    InvalidInput = -2,
    OutOfMemory = -3,
    NotSupported = -4,
    InvalidParameter = -5,
    IOError = -6,
    Cancelled = -7,
    Timeout = -8,
    PluginError = -100
};

struct ProcessResultV2 {
    ErrorCode code;
    const char* error_message;
    
    // Output data
    const void* output_data;
    size_t output_size;
    OutputFormat format;
    
    // Optional: output file path (if plugin writes directly)
    const char* output_filepath;
    
    // Statistics
    uint64_t records_processed;
    uint64_t records_failed;
    double processing_time_ms;
    uint64_t memory_used_mb;
    
    // Cleanup callback (called by host when result is no longer needed)
    void (*cleanup)(void* user_data);
    void* cleanup_user_data;
};

using ProcessResult = ProcessResultV2;

// ============================================================================
// Plugin Lifecycle Functions v2
// ============================================================================

// Version negotiation - called before any other function
typedef VersionCompat (*PluginNegotiateVersionFunc)(uint32_t host_version);

// Initialize plugin with context - called once on load
// Returns: 0 on success, error code on failure
typedef int32_t (*PluginInitFunc)(ContextHandle ctx);

// Get plugin info
typedef const PluginInfo* (*PluginInfoFunc)();

// Create plugin instance
typedef PluginHandle (*PluginCreateFunc)(ContextHandle ctx);

// Destroy plugin instance
typedef void (*PluginDestroyFunc)(PluginHandle handle, ContextHandle ctx);

// Process data
typedef ProcessResult (*PluginProcessFunc)(PluginHandle handle, 
                                            ContextHandle ctx,
                                            const InputData* input);

// Free result (called after host copies data)
typedef void (*PluginFreeResultFunc)(ProcessResult* result, ContextHandle ctx);

// Shutdown plugin - called once on unload
typedef void (*PluginShutdownFunc)(ContextHandle ctx);

// Query plugin for specific capability parameters
typedef const char* (*PluginQueryCapabilityFunc)(PluginCapability cap, 
                                                  const char* param);

// ============================================================================
// Function Name Constants for Dynamic Loading
// ============================================================================

constexpr const char* PLUGIN_NEGOTIATE_VERSION_FUNC = "plugin_negotiate_version";
constexpr const char* PLUGIN_INIT_FUNC = "plugin_init";
constexpr const char* PLUGIN_INFO_FUNC = "plugin_info";
constexpr const char* PLUGIN_CREATE_FUNC = "plugin_create";
constexpr const char* PLUGIN_DESTROY_FUNC = "plugin_destroy";
constexpr const char* PLUGIN_PROCESS_FUNC = "plugin_process";
constexpr const char* PLUGIN_FREE_RESULT_FUNC = "plugin_free_result";
constexpr const char* PLUGIN_SHUTDOWN_FUNC = "plugin_shutdown";
constexpr const char* PLUGIN_QUERY_CAPABILITY_FUNC = "plugin_query_capability";

// ============================================================================
// Backward Compatibility Layer
// ============================================================================

// Convert v1 ProcessResult to v2
inline ProcessResultV2 convertResultV1(const void* v1_result) {
    // Implementation would convert old format
    // This is a placeholder for the concept
    return ProcessResultV2{
        .code = ErrorCode::Success,
        .error_message = nullptr,
        .output_data = nullptr,
        .output_size = 0,
        .format = OutputFormat::Default,
        .output_filepath = nullptr,
        .records_processed = 0,
        .records_failed = 0,
        .processing_time_ms = 0.0,
        .memory_used_mb = 0,
        .cleanup = nullptr,
        .cleanup_user_data = nullptr
    };
}

#ifdef __cplusplus
}
#endif
