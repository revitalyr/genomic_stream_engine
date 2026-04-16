use std::ffi::CString;
use std::os::raw::c_char;

// Opaque pointers for C++ objects
pub type GenomicEngineHandle = *mut std::ffi::c_void;
pub type MatchArrayHandle = *mut std::ffi::c_void;

#[repr(C)]
pub struct Match {
    pub read_id: u64,
    pub position: u64,
}

#[link(name = "genomic_engine", kind = "dylib")]
extern "C" {
    // Engine lifecycle
    pub fn genomic_engine_create(k: u32) -> GenomicEngineHandle;
    pub fn genomic_engine_destroy(handle: GenomicEngineHandle);

    // Data loading
    pub fn genomic_engine_load_fastq(handle: GenomicEngineHandle, filename: *const c_char) -> i32;

    // Query
    pub fn genomic_engine_query(handle: GenomicEngineHandle, pattern: *const c_char) -> MatchArrayHandle;
    pub fn genomic_engine_free_matches(handle: MatchArrayHandle);

    // Match array access
    pub fn genomic_engine_match_count(handle: MatchArrayHandle) -> usize;
    pub fn genomic_engine_get_match(
        handle: MatchArrayHandle,
        index: usize,
        read_id: *mut u64,
        position: *mut u64,
    );

    // Statistics
    pub fn genomic_engine_get_read_count(handle: GenomicEngineHandle) -> u64;
    pub fn genomic_engine_get_index_size(handle: GenomicEngineHandle) -> u64;
}

pub struct GenomicEngine {
    handle: GenomicEngineHandle,
}

impl GenomicEngine {
    pub fn new(k: u32) -> Option<Self> {
        let handle = unsafe { genomic_engine_create(k) };
        if handle.is_null() {
            None
        } else {
            Some(Self { handle })
        }
    }

    pub fn load_fastq(&mut self, filename: &str) -> Result<(), String> {
        let c_filename = CString::new(filename).map_err(|e| e.to_string())?;
        let result = unsafe { genomic_engine_load_fastq(self.handle, c_filename.as_ptr()) };
        if result == 0 {
            Ok(())
        } else {
            Err("Failed to load FASTQ file".to_string())
        }
    }

    pub fn query(&self, pattern: &str) -> Option<Vec<Match>> {
        let c_pattern = CString::new(pattern).ok()?;
        let match_handle = unsafe { genomic_engine_query(self.handle, c_pattern.as_ptr()) };
        
        if match_handle.is_null() {
            return None;
        }

        let count = unsafe { genomic_engine_match_count(match_handle) };
        let mut matches = Vec::with_capacity(count);

        for i in 0..count {
            let mut read_id: u64 = 0;
            let mut position: u64 = 0;
            unsafe {
                genomic_engine_get_match(match_handle, i, &mut read_id, &mut position);
            }
            matches.push(Match { read_id, position });
        }

        unsafe { genomic_engine_free_matches(match_handle) };
        Some(matches)
    }

    pub fn read_count(&self) -> u64 {
        unsafe { genomic_engine_get_read_count(self.handle) }
    }

    pub fn index_size(&self) -> u64 {
        unsafe { genomic_engine_get_index_size(self.handle) }
    }
}

impl Drop for GenomicEngine {
    fn drop(&mut self) {
        if !self.handle.is_null() {
            unsafe { genomic_engine_destroy(self.handle) };
        }
    }
}
