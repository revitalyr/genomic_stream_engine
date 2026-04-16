#include "ffi_interface.h"
#include "genomic_engine.h"
#include <cstring>
#include <memory>

struct MatchArrayWrapper {
    std::vector<Match> matches;
};

extern "C" {

GenomicEngineHandle genomic_engine_create(uint32_t k) {
    try {
        auto* engine = new GenomicEngine(k);
        return static_cast<GenomicEngineHandle>(engine);
    } catch (...) {
        return nullptr;
    }
}

void genomic_engine_destroy(GenomicEngineHandle handle) {
    delete static_cast<GenomicEngine*>(handle);
}

int genomic_engine_load_fastq(GenomicEngineHandle handle, const char* filename) {
    try {
        auto* engine = static_cast<GenomicEngine*>(handle);
        engine->load_fastq(filename);
        return 0;
    } catch (...) {
        return -1;
    }
}

MatchArrayHandle genomic_engine_query(GenomicEngineHandle handle, const char* pattern) {
    try {
        auto* engine = static_cast<GenomicEngine*>(handle);
        const auto* matches = engine->query(pattern);
        
        if (!matches) {
            return nullptr;
        }
        
        auto* wrapper = new MatchArrayWrapper();
        wrapper->matches = *matches;
        return static_cast<MatchArrayHandle>(wrapper);
    } catch (...) {
        return nullptr;
    }
}

void genomic_engine_free_matches(MatchArrayHandle handle) {
    delete static_cast<MatchArrayWrapper*>(handle);
}

size_t genomic_engine_match_count(MatchArrayHandle handle) {
    if (!handle) return 0;
    auto* wrapper = static_cast<MatchArrayWrapper*>(handle);
    return wrapper->matches.size();
}

void genomic_engine_get_match(MatchArrayHandle handle, size_t index,
                              uint64_t* read_id, uint64_t* position) {
    if (!handle || !read_id || !position) return;
    auto* wrapper = static_cast<MatchArrayWrapper*>(handle);
    if (index >= wrapper->matches.size()) return;
    
    *read_id = static_cast<uint64_t>(wrapper->matches[index].read_id);
    *position = static_cast<uint64_t>(wrapper->matches[index].position);
}

uint64_t genomic_engine_get_read_count(GenomicEngineHandle handle) {
    if (!handle) return 0;
    auto* engine = static_cast<GenomicEngine*>(handle);
    return static_cast<uint64_t>(engine->get_read_count());
}

uint64_t genomic_engine_get_index_size(GenomicEngineHandle handle) {
    if (!handle) return 0;
    auto* engine = static_cast<GenomicEngine*>(handle);
    return static_cast<uint64_t>(engine->get_index_size());
}

}
