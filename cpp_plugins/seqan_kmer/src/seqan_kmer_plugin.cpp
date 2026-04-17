#include "plugin_api.h"
#include "kmer_index.h"
#include <cstring>
#include <memory>
#include <sstream>
#include <fstream>

// SeqAn3 includes
#ifdef SEQAN3_HAS_ZLIB
    #include <seqan3/io/sequence_file/format_fastq_gz.hpp>
#endif

namespace genomic {

// Plugin instance structure
struct SeqanKmerInstance {
    std::unique_ptr<KmerIndex> kmer_index;
    std::unique_ptr<MinimizerIndex> minimizer_index;
    uint32_t kmer_size = 31;
    bool use_minimizers = false;
    std::string last_error;
};

} // namespace genomic

using namespace genomic;

// C API exports
extern "C" {

GENOMIC_PLUGIN_API const PluginInfo* plugin_info() {
    static PluginInfo info = {
        GENOMIC_PLUGIN_API_VERSION,
        "seqan_kmer",
        "0.1.0",
        "SeqAn3-based k-mer indexing plugin with minimizer support",
        "GenomicStreamEngine",
        static_cast<PluginCapability>(
            PluginCapability::FastqInput |
            PluginCapability::FastaInput |
            PluginCapability::KmerOutput |
            PluginCapability::JsonExport
        ),
        15,   // min k-mer size
        63    // max k-mer size
    };
    return &info;
}

GENOMIC_PLUGIN_API PluginHandle plugin_create() {
    auto* instance = new SeqanKmerInstance();
    instance->kmer_index = std::make_unique<KmerIndex>(instance->kmer_size);
    return static_cast<PluginHandle>(instance);
}

GENOMIC_PLUGIN_API void plugin_destroy(PluginHandle handle) {
    if (handle) {
        delete static_cast<SeqanKmerInstance*>(handle);
    }
}

GENOMIC_PLUGIN_API ProcessResult plugin_process(PluginHandle handle, const InputData* input) {
    ProcessResult result = {0, nullptr, nullptr, 0, OutputFormat::Json};
    
    if (!handle || !input) {
        result.success = 0;
        result.error_message = "Invalid handle or input";
        return result;
    }
    
    auto* instance = static_cast<SeqanKmerInstance*>(handle);
    
    try {
        // Update k-mer size from input if provided
        if (input->kmer_size >= 15 && input->kmer_size <= 63) {
            if (input->kmer_size != instance->kmer_size) {
                instance->kmer_size = input->kmer_size;
                instance->kmer_index = std::make_unique<KmerIndex>(instance->kmer_size);
            }
        }
        
        // Process based on input type
        bool success = false;
        
        if (input->type == InputType::Fastq || input->type == InputType::Fasta) {
            if (input->filepath) {
                success = instance->kmer_index->buildFromFastq(input->filepath);
            } else if (input->data && input->data_size > 0) {
                // Build from raw sequence data
                std::string sequence(static_cast<const char*>(input->data), input->data_size);
                instance->kmer_index->buildFromSequence(sequence);
                success = true;
            }
        } else if (input->type == InputType::Text) {
            // Treat as raw sequence
            if (input->data && input->data_size > 0) {
                std::string sequence(static_cast<const char*>(input->data), input->data_size);
                // Remove whitespace
                sequence.erase(
                    std::remove_if(sequence.begin(), sequence.end(), ::isspace),
                    sequence.end()
                );
                instance->kmer_index->buildFromSequence(sequence);
                success = true;
            }
        }
        
        if (!success) {
            result.success = 0;
            result.error_message = "Failed to build k-mer index";
            return result;
        }
        
        // Generate output based on format
        std::string output;
        if (input->flags & 0x1) {
            // Histogram mode
            output = instance->kmer_index->exportHistogramJson();
        } else {
            // Full index mode
            output = instance->kmer_index->exportToJson();
        }
        
        // Allocate output data
        char* output_data = new char[output.size() + 1];
        std::memcpy(output_data, output.c_str(), output.size() + 1);
        
        result.success = 1;
        result.output_data = output_data;
        result.output_size = output.size();
        result.format = OutputFormat::Json;
        
    } catch (const std::exception& e) {
        result.success = 0;
        instance->last_error = e.what();
        result.error_message = instance->last_error.c_str();
    }
    
    return result;
}

GENOMIC_PLUGIN_API void plugin_free_result(ProcessResult* result) {
    if (result && result->output_data) {
        delete[] static_cast<const char*>(result->output_data);
        result->output_data = nullptr;
        result->output_size = 0;
    }
}

} // extern "C"
