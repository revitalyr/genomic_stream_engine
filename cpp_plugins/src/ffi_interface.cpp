#include "ffi_interface.h"
#include "genomic_engine.h"
#include <cstring>
#include <memory>

// Wrapper structure to hold match results for C interface
// This allows returning a vector of matches as an opaque pointer
struct MatchArrayWrapper {
    std::vector<Match> matches;
};

extern "C" {

// Create a new GenomicEngine instance
GenomicEngineHandle genomic_engine_create(uint32_t k) {
    try {
        auto* engine = new GenomicEngine(k);
        return static_cast<GenomicEngineHandle>(engine);
    } catch (...) {
        // Return nullptr on any exception to prevent C++ exceptions from crossing the FFI boundary
        return nullptr;
    }
}

// Destroy a GenomicEngine instance
void genomic_engine_destroy(GenomicEngineHandle handle) {
    delete static_cast<GenomicEngine*>(handle);
}

// Load a FASTQ file into the engine
int genomic_engine_load_fastq(GenomicEngineHandle handle, const char* filename) {
    try {
        auto* engine = static_cast<GenomicEngine*>(handle);
        engine->load_fastq(filename);
        return 0;
    } catch (...) {
        // Return -1 on any exception
        return -1;
    }
}

// Query the engine for pattern matches
MatchArrayHandle genomic_engine_query(GenomicEngineHandle handle, const char* pattern) {
    try {
        auto* engine = static_cast<GenomicEngine*>(handle);
        const auto* matches = engine->query(pattern);

        if (!matches) {
            return nullptr;
        }

        // Create a wrapper to hold the match results
        auto* wrapper = new MatchArrayWrapper();
        wrapper->matches = *matches;
        return static_cast<MatchArrayHandle>(wrapper);
    } catch (...) {
        return nullptr;
    }
}

// Free the memory allocated for match results
void genomic_engine_free_matches(MatchArrayHandle handle) {
    delete static_cast<MatchArrayWrapper*>(handle);
}

// Get the number of matches in a match array
size_t genomic_engine_match_count(MatchArrayHandle handle) {
    if (!handle) return 0;
    auto* wrapper = static_cast<MatchArrayWrapper*>(handle);
    return wrapper->matches.size();
}

// Get a specific match from a match array
void genomic_engine_get_match(MatchArrayHandle handle, size_t index,
                              uint64_t* read_id, uint64_t* position) {
    // Validate parameters
    if (!handle || !read_id || !position) return;
    auto* wrapper = static_cast<MatchArrayWrapper*>(handle);
    if (index >= wrapper->matches.size()) return;

    // Extract match data and convert to uint64_t for C interface
    *read_id = static_cast<uint64_t>(wrapper->matches[index].read_id);
    *position = static_cast<uint64_t>(wrapper->matches[index].position);
}

// Get the number of reads loaded in the engine
uint64_t genomic_engine_get_read_count(GenomicEngineHandle handle) {
    if (!handle) return 0;
    auto* engine = static_cast<GenomicEngine*>(handle);
    return static_cast<uint64_t>(engine->get_read_count());
}

// Get the size of the k-mer index
uint64_t genomic_engine_get_index_size(GenomicEngineHandle handle) {
    if (!handle) return 0;
    auto* engine = static_cast<GenomicEngine*>(handle);
    return static_cast<uint64_t>(engine->get_index_size());
}

}
