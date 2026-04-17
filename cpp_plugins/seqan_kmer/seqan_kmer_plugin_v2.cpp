// seqan_kmer_plugin_v2.cpp - Example plugin using Plugin API v2
// Demonstrates type-safe handles, PluginContext, and lifecycle hooks

#include "plugin_api_v2.h"
#include <seqan3/core/platform.hpp>
#include <seqan3/search/kmer_index/shape.hpp>
#include <seqan3/search/kmer_index/minimiser.hpp>
#include <seqan3/io/sequence_file/input.hpp>

#include <vector>
#include <string>
#include <memory>
#include <chrono>

namespace genomic {

// Type-safe plugin instance with RAII
class SeqanKmerPluginV2 {
public:
    explicit SeqanKmerPluginV2(ContextHandle ctx) 
        : ctx_(ctx), pool_(nullptr) {
        
        // Log initialization
        if (ctx && ctx->log) {
            ctx->log(ctx, LogLevel::Info, "SeqanKmerPluginV2: Initializing");
        }
        
        // Create memory pool if available
        if (ctx && ctx->create_pool) {
            pool_ = ctx->create_pool(ctx, 1024 * 1024);  // 1MB blocks
        }
        
        // Record start time for statistics
        start_time_ = std::chrono::steady_clock::now();
    }
    
    ~SeqanKmerPluginV2() {
        // Cleanup
        if (pool_ && ctx_ && ctx_->destroy_pool) {
            ctx_->destroy_pool(ctx_, pool_);
        }
        
        if (ctx_ && ctx_->log) {
            ctx_->log(ctx_, LogLevel::Info, "SeqanKmerPluginV2: Destroyed");
        }
    }
    
    ProcessResult process(const InputData* input) {
        auto start = std::chrono::steady_clock::now();
        
        // Validate input
        if (!input) {
            return makeError(ErrorCode::InvalidInput, "Null input");
        }
        
        if (input->type != InputType::Fastq && input->type != InputType::Fasta) {
            return makeError(ErrorCode::NotSupported, "Only FASTQ/FASTA supported");
        }
        
        // Log processing start
        if (ctx_ && ctx_->log) {
            ctx_->log(ctx_, LogLevel::Info, 
                ("Processing: " + std::string(input->filepath)).c_str());
        }
        
        // Report progress
        if (ctx_ && ctx_->progress) {
            ctx_->progress(ctx_, 0, "Loading sequences");
        }
        
        // Build k-mer index using SeqAn3
        try {
            auto result = buildKmerIndex(input);
            
            auto end = std::chrono::steady_clock::now();
            double ms = std::chrono::duration<double, std::milli>(end - start).count();
            result.processing_time_ms = ms;
            
            return result;
            
        } catch (const std::exception& e) {
            return makeError(ErrorCode::PluginError, e.what());
        }
    }
    
private:
    ContextHandle ctx_;
    PoolHandle pool_;
    std::chrono::steady_clock::time_point start_time_;
    
    ProcessResult buildKmerIndex(const InputData* input) {
        // This would use SeqAn3 minimizer index
        // For demonstration, return mock result
        
        // Use host-provided allocator if available
        void* output_data = nullptr;
        if (ctx_ && ctx_->alloc) {
            output_data = ctx_->alloc(ctx_, 1024, AllocFlags::Default);
        }
        
        ProcessResult result{};
        result.code = ErrorCode::Success;
        result.output_data = output_data;
        result.output_size = 1024;
        result.format = OutputFormat::Binary;
        result.records_processed = 1000;  // Mock value
        result.cleanup = &defaultCleanup;
        result.cleanup_user_data = output_data;
        
        return result;
    }
    
    ProcessResult makeError(ErrorCode code, const char* msg) {
        // Use host allocator for error message
        char* error_msg = nullptr;
        if (ctx_ && ctx_->alloc) {
            size_t len = std::strlen(msg) + 1;
            error_msg = static_cast<char*>(ctx_->alloc(ctx_, len, AllocFlags::Default));
            if (error_msg) {
                std::strcpy(error_msg, msg);
            }
        }
        
        ProcessResult result{};
        result.code = code;
        result.error_message = error_msg ? error_msg : msg;
        result.cleanup = &defaultCleanup;
        result.cleanup_user_data = error_msg;
        return result;
    }
    
    static void defaultCleanup(void* user_data) {
        // Host will call this to free data
        // In real implementation, use host's free function
    }
};

// ============================================================================
// C API Implementation
// ============================================================================

// Global context for module-level operations
static ContextHandle g_ctx = nullptr;

// Version negotiation
extern "C" GENOMIC_PLUGIN_API 
VersionCompat plugin_negotiate_version(uint32_t host_version) {
    if (host_version == GENOMIC_PLUGIN_API_VERSION) {
        return VersionCompat::Compatible;
    } else if (host_version < GENOMIC_PLUGIN_API_VERSION) {
        return VersionCompat::BackwardCompat;  // We're newer
    } else {
        return VersionCompat::Incompatible;
    }
}

// Module initialization
extern "C" GENOMIC_PLUGIN_API 
int32_t plugin_init(ContextHandle ctx) {
    g_ctx = ctx;
    
    if (ctx && ctx->log) {
        ctx->log(ctx, LogLevel::Info, 
            "SeqanKmerPluginV2: Module initialized (API v2)");
    }
    
    // Initialize SeqAn3 (if needed)
    // seqan3::contrib::...
    
    return 0;  // Success
}

// Plugin info
extern "C" GENOMIC_PLUGIN_API 
const PluginInfo* plugin_info() {
    static const PluginInfo info = {
        .api_version = GENOMIC_PLUGIN_API_VERSION,
        .name = "seqan_kmer_v2",
        .version = "2.0.0",
        .description = "SeqAn3-based k-mer indexing plugin with API v2",
        .author = "GenomicStreamEngine",
        .license = "MIT",
        .url = "https://github.com/genomic-engine/seqan_kmer",
        .capabilities = PluginCapability::FastqInput | 
                      PluginCapability::FastaInput |
                      PluginCapability::KmerOutput |
                      PluginCapability::JsonExport |
                      PluginCapability::Parallel,
        .min_kmer_size = 3,
        .max_kmer_size = 32,
        .max_memory_mb = 4096,
        .recommended_threads = 8,
        .abi_signature = "MSVC/AMD64/C++20"
    };
    return &info;
}

// Create plugin instance
extern "C" GENOMIC_PLUGIN_API 
PluginHandle plugin_create(ContextHandle ctx) {
    auto* plugin = new (std::nothrow) SeqanKmerPluginV2(ctx);
    return reinterpret_cast<PluginHandle>(plugin);
}

// Destroy plugin instance
extern "C" GENOMIC_PLUGIN_API 
void plugin_destroy(PluginHandle handle, ContextHandle ctx) {
    if (handle) {
        auto* plugin = reinterpret_cast<SeqanKmerPluginV2*>(handle);
        delete plugin;
    }
}

// Process data
extern "C" GENOMIC_PLUGIN_API 
ProcessResult plugin_process(PluginHandle handle, 
                             ContextHandle ctx,
                             const InputData* input) {
    if (!handle) {
        ProcessResult result{};
        result.code = ErrorCode::InvalidParameter;
        result.error_message = "Null plugin handle";
        return result;
    }
    
    auto* plugin = reinterpret_cast<SeqanKmerPluginV2*>(handle);
    return plugin->process(input);
}

// Free result
extern "C" GENOMIC_PLUGIN_API 
void plugin_free_result(ProcessResult* result, ContextHandle ctx) {
    if (!result) return;
    
    // Call cleanup callback if provided
    if (result->cleanup) {
        result->cleanup(result->cleanup_user_data);
    }
    
    // Use host's free for error message
    if (result->error_message && ctx && ctx->free) {
        ctx->free(ctx, const_cast<void*>(static_cast<const void*>(result->error_message)));
    }
    
    // Zero out result
    *result = ProcessResult{};
}

// Module shutdown
extern "C" GENOMIC_PLUGIN_API 
void plugin_shutdown(ContextHandle ctx) {
    if (ctx && ctx->log) {
        ctx->log(ctx, LogLevel::Info, "SeqanKmerPluginV2: Module shutdown");
    }
    
    g_ctx = nullptr;
}

// Query capability parameters
extern "C" GENOMIC_PLUGIN_API 
const char* plugin_query_capability(PluginCapability cap, const char* param) {
    if (std::strcmp(param, "simd") == 0) {
        #ifdef __AVX2__
        return "AVX2";
        #elif defined(__SSE4_2__)
        return "SSE4.2";
        #else
        return "None";
        #endif
    }
    
    if (std::strcmp(param, "max_sequences") == 0) {
        return "10000000";  // 10M sequences
    }
    
    return nullptr;
}

} // namespace genomic
