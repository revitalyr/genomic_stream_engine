export module ffi_interface;

import <cstdint>;
import <cstddef>;

/// @file
/// @brief C-compatible FFI interface for GenomicEngine
///
/// This module provides a C-compatible Foreign Function Interface (FFI)
/// for the GenomicEngine, allowing integration with Rust and other languages.
/// All functions use opaque pointers to hide C++ implementation details.

/// @brief Windows DLL export/import macros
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

/// @brief Opaque pointer to a GenomicEngine instance
///
/// This handle represents a GenomicEngine object from the C interface perspective.
/// The actual C++ object is hidden to maintain ABI compatibility.
typedef void* GenomicEngineHandle;

/// @brief Opaque pointer to a match array result
///
/// This handle represents an array of Match objects returned from a query.
/// The caller must free this handle using genomic_engine_free_matches.
typedef void* MatchArrayHandle;

/// @brief Creates a new GenomicEngine instance with the specified k-mer size
///
/// @param k The k-mer size to use for indexing (typically 3-31)
/// @return Handle to the created engine, or nullptr on failure
GENOMIC_ENGINE_API GenomicEngineHandle genomic_engine_create(uint32_t k);

/// @brief Destroys a GenomicEngine instance and releases all resources
///
/// @param handle Handle to the engine to destroy (must be a valid handle)
GENOMIC_ENGINE_API void genomic_engine_destroy(GenomicEngineHandle handle);

/// @brief Loads a FASTQ file and builds the k-mer index
///
/// @param handle Handle to the engine (must be a valid handle)
/// @param filename Path to the FASTQ file to load
/// @return 0 on success, non-zero on failure
GENOMIC_ENGINE_API int genomic_engine_load_fastq(GenomicEngineHandle handle, const char* filename);

/// @brief Queries the index for all occurrences of a pattern
///
/// @param handle Handle to the engine (must be a valid handle)
/// @param pattern The pattern to search for (must match k-mer size)
/// @return Handle to the match array, or nullptr if pattern not found
GENOMIC_ENGINE_API MatchArrayHandle genomic_engine_query(GenomicEngineHandle handle, const char* pattern);

/// @brief Frees the memory allocated for a match array
///
/// @param handle Handle to the match array to free (must be a valid handle)
GENOMIC_ENGINE_API void genomic_engine_free_matches(MatchArrayHandle handle);

/// @brief Returns the number of matches in a match array
///
/// @param handle Handle to the match array (must be a valid handle)
/// @return Number of matches in the array
GENOMIC_ENGINE_API size_t genomic_engine_match_count(MatchArrayHandle handle);

/// @brief Retrieves a specific match from a match array
///
/// @param handle Handle to the match array (must be a valid handle)
/// @param index Index of the match to retrieve (0-based)
/// @param read_id Output parameter for the read ID
/// @param position Output parameter for the position within the read
GENOMIC_ENGINE_API void genomic_engine_get_match(MatchArrayHandle handle, size_t index,
                              uint64_t* read_id, uint64_t* position);

/// @brief Returns the number of reads loaded in the engine
///
/// @param handle Handle to the engine (must be a valid handle)
/// @return Number of loaded reads
GENOMIC_ENGINE_API uint64_t genomic_engine_get_read_count(GenomicEngineHandle handle);

/// @brief Returns the number of unique k-mers in the index
///
/// @param handle Handle to the engine (must be a valid handle)
/// @return Size of the k-mer index
GENOMIC_ENGINE_API uint64_t genomic_engine_get_index_size(GenomicEngineHandle handle);

#ifdef __cplusplus
}
#endif
