#pragma once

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

// Version info
#define GENOMIC_PLUGIN_API_VERSION 1

// Opaque handle types
struct PluginInstance;
using PluginHandle = PluginInstance*;

// Plugin capabilities bitmask
enum class PluginCapability : uint32_t {
    None = 0,
    FastqInput = 1 << 0,
    FastaInput = 1 << 1,
    BamInput = 1 << 2,
    VcfInput = 1 << 3,
    KmerOutput = 1 << 4,
    AlignmentOutput = 1 << 5,
    CoverageOutput = 1 << 6,
    StatsOutput = 1 << 7,
    JsonExport = 1 << 8,
    BinaryExport = 1 << 9,
    All = 0xFFFFFFFF
};

inline PluginCapability operator|(PluginCapability a, PluginCapability b) {
    return static_cast<PluginCapability>(
        static_cast<uint32_t>(a) | static_cast<uint32_t>(b)
    );
}

inline bool hasCapability(PluginCapability flags, PluginCapability cap) {
    return (static_cast<uint32_t>(flags) & static_cast<uint32_t>(cap)) != 0;
}

// Plugin information
struct PluginInfo {
    uint32_t api_version;
    const char* name;
    const char* version;
    const char* description;
    const char* author;
    PluginCapability capabilities;
    uint32_t min_kmer_size;
    uint32_t max_kmer_size;
};

// Input data types
enum class InputType : uint32_t {
    Unknown = 0,
    Fastq,
    Fasta,
    Bam,
    Cram,
    Vcf,
    Bcf,
    Text,
    Binary,
    Json
};

// Output format
enum class OutputFormat : uint32_t {
    Default = 0,
    Json,
    Binary,
    Text,
    Csv,
    Tsv
};

// Input data descriptor
struct InputData {
    InputType type;
    const char* filepath;
    const void* data;
    size_t data_size;
    uint32_t kmer_size;  // For k-mer operations
    const char* reference;  // For alignment
    uint32_t flags;
};

// Processing result
struct ProcessResult {
    int success;
    const char* error_message;
    const void* output_data;
    size_t output_size;
    OutputFormat format;
};

// Plugin lifecycle functions (exported by each plugin)
typedef const PluginInfo* (*PluginInfoFunc)();
typedef PluginHandle (*PluginCreateFunc)();
typedef void (*PluginDestroyFunc)(PluginHandle handle);
typedef ProcessResult (*PluginProcessFunc)(PluginHandle handle, const InputData* input);
typedef void (*PluginFreeResultFunc)(ProcessResult* result);

// Function name constants for dynamic loading
constexpr const char* PLUGIN_INFO_FUNC = "plugin_info";
constexpr const char* PLUGIN_CREATE_FUNC = "plugin_create";
constexpr const char* PLUGIN_DESTROY_FUNC = "plugin_destroy";
constexpr const char* PLUGIN_PROCESS_FUNC = "plugin_process";
constexpr const char* PLUGIN_FREE_RESULT_FUNC = "plugin_free_result";

#ifdef __cplusplus
}
#endif
