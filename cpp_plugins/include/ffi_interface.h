#pragma once

#include <cstdint>
#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

// Opaque pointers for C++ objects
typedef void* GenomicEngineHandle;
typedef void* MatchArrayHandle;

// Engine lifecycle
GenomicEngineHandle genomic_engine_create(uint32_t k);
void genomic_engine_destroy(GenomicEngineHandle handle);

// Data loading
int genomic_engine_load_fastq(GenomicEngineHandle handle, const char* filename);

// Query
MatchArrayHandle genomic_engine_query(GenomicEngineHandle handle, const char* pattern);
void genomic_engine_free_matches(MatchArrayHandle handle);

// Match array access
size_t genomic_engine_match_count(MatchArrayHandle handle);
void genomic_engine_get_match(MatchArrayHandle handle, size_t index, 
                              uint64_t* read_id, uint64_t* position);

// Statistics
uint64_t genomic_engine_get_read_count(GenomicEngineHandle handle);
uint64_t genomic_engine_get_index_size(GenomicEngineHandle handle);

#ifdef __cplusplus
}
#endif
