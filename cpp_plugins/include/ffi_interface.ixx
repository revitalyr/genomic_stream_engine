export module ffi_interface;

import <cstdint>;
import <cstddef>;

// Windows DLL export/import macros
#ifdef _WIN32
    #ifdef GENOMIC_ENGINE_EXPORTS
        #define GENOMIC_ENGINE_API __declspec(dllexport)
    #else
        #define GENOMIC_ENGINE_API __declspec(dllimport)
    #endif
#else
    #define GENOMIC_ENGINE_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Opaque pointers for C++ objects
typedef void* GenomicEngineHandle;
typedef void* MatchArrayHandle;

// Engine lifecycle
GENOMIC_ENGINE_API GenomicEngineHandle genomic_engine_create(uint32_t k);
GENOMIC_ENGINE_API void genomic_engine_destroy(GenomicEngineHandle handle);

// Data loading
GENOMIC_ENGINE_API int genomic_engine_load_fastq(GenomicEngineHandle handle, const char* filename);

// Query
GENOMIC_ENGINE_API MatchArrayHandle genomic_engine_query(GenomicEngineHandle handle, const char* pattern);
GENOMIC_ENGINE_API void genomic_engine_free_matches(MatchArrayHandle handle);

// Match array access
GENOMIC_ENGINE_API size_t genomic_engine_match_count(MatchArrayHandle handle);
GENOMIC_ENGINE_API void genomic_engine_get_match(MatchArrayHandle handle, size_t index, 
                              uint64_t* read_id, uint64_t* position);

// Statistics
GENOMIC_ENGINE_API uint64_t genomic_engine_get_read_count(GenomicEngineHandle handle);
GENOMIC_ENGINE_API uint64_t genomic_engine_get_index_size(GenomicEngineHandle handle);

#ifdef __cplusplus
}
#endif
