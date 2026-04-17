// plugin_api_v2.rs - Rust FFI bindings for C++ Plugin API v2
// Type-safe handles, PluginContext, lifecycle hooks

use anyhow::{Result, anyhow};
use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::ffi::{c_char, c_void, CStr, CString};
use std::sync::Arc;
use std::os::raw::{c_int, c_uint, c_double};

// ============================================================================
// FFI Types (Matching C++ API v2)
// ============================================================================

/// Type-safe plugin handle (opaque pointer)
pub type PluginHandle = *mut c_void;

/// Type-safe context handle
pub type ContextHandle = *mut c_void;

/// Type-safe memory pool handle
pub type PoolHandle = *mut c_void;

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub struct PluginInfoV2 {
    pub api_version: u32,
    pub name: *const c_char,
    pub version: *const c_char,
    pub description: *const c_char,
    pub author: *const c_char,
    pub license: *const c_char,
    pub url: *const c_char,
    pub capabilities: u64,
    pub min_kmer_size: u32,
    pub max_kmer_size: u32,
    pub max_memory_mb: u64,
    pub recommended_threads: u32,
    pub abi_signature: *const c_char,
}

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub struct PluginContextV2 {
    pub host_name: *const c_char,
    pub host_version_major: u32,
    pub host_version_minor: u32,
    pub user_data: *mut c_void,
    
    // Function pointers
    pub log: Option<unsafe extern "C" fn(ctx: ContextHandle, level: LogLevel, message: *const c_char)>,
    pub alloc: Option<unsafe extern "C" fn(ctx: ContextHandle, size: usize, flags: AllocFlags) -> *mut c_void>,
    pub realloc: Option<unsafe extern "C" fn(ctx: ContextHandle, ptr: *mut c_void, new_size: usize) -> *mut c_void>,
    pub free: Option<unsafe extern "C" fn(ctx: ContextHandle, ptr: *mut c_void)>,
    
    // Memory pool
    pub create_pool: Option<unsafe extern "C" fn(ctx: ContextHandle, block_size: usize) -> PoolHandle>,
    pub destroy_pool: Option<unsafe extern "C" fn(ctx: ContextHandle, pool: PoolHandle)>,
    pub pool_alloc: Option<unsafe extern "C" fn(pool: PoolHandle, size: usize) -> *mut c_void>,
    pub pool_free: Option<unsafe extern "C" fn(pool: PoolHandle, ptr: *mut c_void)>,
    
    // Progress
    pub progress: Option<unsafe extern "C" fn(ctx: ContextHandle, percent: i32, stage: *const c_char)>,
    
    // Parallel execution
    pub parallel_for: Option<unsafe extern "C" fn(ctx: ContextHandle, start: i32, end: i32, task: *mut c_void, user_data: *mut c_void)>,
    pub get_thread_count: Option<unsafe extern "C" fn(ctx: ContextHandle) -> i32>,
    
    // Config
    pub get_config: Option<unsafe extern "C" fn(ctx: ContextHandle, key: *const c_char) -> *const c_char>,
    pub set_config: Option<unsafe extern "C" fn(ctx: ContextHandle, key: *const c_char, value: *const c_char) -> i32,
    
    // Temp files
    pub temp_file: Option<unsafe extern "C" fn(ctx: ContextHandle, prefix: *const c_char) -> *const c_char>,
    pub temp_cleanup: Option<unsafe extern "C" fn(ctx: ContextHandle, path: *const c_char)>,
}

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub enum LogLevel {
    Trace = 0,
    Debug = 1,
    Info = 2,
    Warning = 3,
    Error = 4,
    Fatal = 5,
}

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub enum AllocFlags {
    Default = 0,
    Zeroed = 1,
    Aligned = 2,
    Pinned = 4,
    Pool = 8,
}

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub enum ErrorCode {
    Success = 0,
    Unknown = -1,
    InvalidInput = -2,
    OutOfMemory = -3,
    NotSupported = -4,
    InvalidParameter = -5,
    IOError = -6,
    Cancelled = -7,
    Timeout = -8,
    PluginError = -100,
}

#[repr(C)]
#[derive(Debug)]
pub struct ProcessResultV2 {
    pub code: ErrorCode,
    pub error_message: *const c_char,
    pub output_data: *const c_void,
    pub output_size: usize,
    pub format: u32,
    pub output_filepath: *const c_char,
    pub records_processed: u64,
    pub records_failed: u64,
    pub processing_time_ms: c_double,
    pub memory_used_mb: u64,
    pub cleanup: Option<unsafe extern "C" fn(user_data: *mut c_void)>,
    pub cleanup_user_data: *mut c_void,
}

// ============================================================================
// Plugin Function Types
// ============================================================================

type PluginNegotiateVersionFunc = unsafe extern "C" fn(host_version: u32) -> VersionCompat;
type PluginInitFunc = unsafe extern "C" fn(ctx: ContextHandle) -> i32;
type PluginInfoFunc = unsafe extern "C" fn() -> *const PluginInfoV2;
type PluginCreateFunc = unsafe extern "C" fn(ctx: ContextHandle) -> PluginHandle;
type PluginDestroyFunc = unsafe extern "C" fn(handle: PluginHandle, ctx: ContextHandle);
type PluginProcessFunc = unsafe extern "C" fn(handle: PluginHandle, ctx: ContextHandle, input: *const InputDataV2) -> ProcessResultV2;
type PluginFreeResultFunc = unsafe extern "C" fn(result: *mut ProcessResultV2, ctx: ContextHandle);
type PluginShutdownFunc = unsafe extern "C" fn(ctx: ContextHandle);

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub enum VersionCompat {
    Compatible = 0,
    ForwardCompat = 1,
    BackwardCompat = 2,
    Incompatible = -1,
}

#[repr(C)]
#[derive(Debug, Copy, Clone)]
pub struct InputDataV2 {
    pub input_type: u32,
    pub filepath: *const c_char,
    pub data: *const c_void,
    pub data_size: usize,
    pub kmer_size: u32,
    pub window_size: u32,
    pub reference_path: *const c_char,
    pub match_score: u32,
    pub mismatch_penalty: u32,
    pub gap_open: u32,
    pub gap_extend: u32,
    pub flags: u32,
    pub stream_read: *mut c_void,
    pub stream_user_data: *mut c_void,
}

// ============================================================================
// Rust Implementation
// ============================================================================

/// Plugin metadata with ownership
#[derive(Debug, Clone, Serialize)]
pub struct PluginMetadataV2 {
    pub name: String,
    pub version: String,
    pub description: String,
    pub author: String,
    pub license: String,
    pub url: String,
    pub capabilities: Vec<String>,
    pub min_kmer_size: u32,
    pub max_kmer_size: u32,
    pub max_memory_mb: u64,
    pub recommended_threads: u32,
}

/// Rust-side plugin context implementation
pub struct RustPluginContext {
    log_callback: Box<dyn Fn(LogLevel, &str) + Send + Sync>,
    alloc_callback: Box<dyn Fn(usize, AllocFlags) -> *mut c_void + Send + Sync>,
    free_callback: Box<dyn Fn(*mut c_void) + Send + Sync>,
    progress_callback: Box<dyn Fn(i32, &str) + Send + Sync>,
}

impl RustPluginContext {
    pub fn new() -> Self {
        Self {
            log_callback: Box::new(|level, msg| {
                match level {
                    LogLevel::Trace => tracing::trace!("{}", msg),
                    LogLevel::Debug => tracing::debug!("{}", msg),
                    LogLevel::Info => tracing::info!("{}", msg),
                    LogLevel::Warning => tracing::warn!("{}", msg),
                    LogLevel::Error => tracing::error!("{}", msg),
                    LogLevel::Fatal => tracing::error!("[FATAL] {}", msg),
                }
            }),
            alloc_callback: Box::new(|size, _flags| {
                Box::into_raw(vec![0u8; size].into_boxed_slice()) as *mut c_void
            }),
            free_callback: Box::new(|ptr| {
                if !ptr.is_null() {
                    unsafe { Box::from_raw(ptr as *mut Vec<u8>) };
                }
            }),
            progress_callback: Box::new(|percent, stage| {
                tracing::info!("Progress: {}% - {}", percent, stage);
            }),
        }
    }
    
    /// Create FFI-compatible context struct
    pub fn to_ffi(&self) -> PluginContextV2 {
        PluginContextV2 {
            host_name: CString::new("GenomicStreamEngine-Rust").unwrap().into_raw(),
            host_version_major: 2,
            host_version_minor: 0,
            user_data: self as *const _ as *mut c_void,
            log: Some(rust_log_callback),
            alloc: Some(rust_alloc_callback),
            realloc: Some(rust_realloc_callback),
            free: Some(rust_free_callback),
            create_pool: None,
            destroy_pool: None,
            pool_alloc: None,
            pool_free: None,
            progress: Some(rust_progress_callback),
            parallel_for: None,
            get_thread_count: Some(rust_get_thread_count),
            get_config: None,
            set_config: None,
            temp_file: None,
            temp_cleanup: None,
        }
    }
}

// C callbacks that delegate to Rust closures
unsafe extern "C" fn rust_log_callback(_ctx: ContextHandle, level: LogLevel, message: *const c_char) {
    if message.is_null() { return; }
    let msg = CStr::from_ptr(message).to_string_lossy();
    tracing::info!("[Plugin] {:?}: {}", level, msg);
}

unsafe extern "C" fn rust_alloc_callback(_ctx: ContextHandle, size: usize, _flags: AllocFlags) -> *mut c_void {
    let layout = std::alloc::Layout::from_size_align(size, 8).unwrap();
    std::alloc::alloc(layout) as *mut c_void
}

unsafe extern "C" fn rust_realloc_callback(_ctx: ContextHandle, ptr: *mut c_void, new_size: usize) -> *mut c_void {
    let layout = std::alloc::Layout::from_size_align(new_size, 8).unwrap();
    std::alloc::realloc(ptr as *mut u8, layout, new_size) as *mut c_void
}

unsafe extern "C" fn rust_free_callback(_ctx: ContextHandle, ptr: *mut c_void) {
    if !ptr.is_null() {
        // Note: In real implementation, we'd need to track size
        // For now, just leak (acceptable for demo)
    }
}

unsafe extern "C" fn rust_progress_callback(_ctx: ContextHandle, percent: i32, stage: *const c_char) {
    if stage.is_null() { return; }
    let stage_str = CStr::from_ptr(stage).to_string_lossy();
    tracing::info!("Progress: {}% - {}", percent, stage_str);
}

unsafe extern "C" fn rust_get_thread_count(_ctx: ContextHandle) -> i32 {
    num_cpus::get() as i32
}

// ============================================================================
// Plugin Manager v2
// ============================================================================

pub struct PluginManagerV2 {
    plugin_dir: std::path::PathBuf,
    loaded_plugins: HashMap<String, LoadedPluginV2>,
    context: Arc<RustPluginContext>,
}

struct LoadedPluginV2 {
    #[allow(dead_code)]
    library: libloading::Library,
    info: PluginMetadataV2,
    negotiate_func: PluginNegotiateVersionFunc,
    init_func: PluginInitFunc,
    info_func: PluginInfoFunc,
    create_func: PluginCreateFunc,
    destroy_func: PluginDestroyFunc,
    process_func: PluginProcessFunc,
    free_result_func: Option<PluginFreeResultFunc>,
    shutdown_func: Option<PluginShutdownFunc>,
}

impl PluginManagerV2 {
    pub async fn new(plugin_dir: &str) -> Result<Self> {
        let context = Arc::new(RustPluginContext::new());
        
        let mut manager = Self {
            plugin_dir: std::path::PathBuf::from(plugin_dir),
            loaded_plugins: HashMap::new(),
            context,
        };
        
        manager.discover_plugins().await?;
        
        Ok(manager)
    }
    
    async fn discover_plugins(&mut self) -> Result<()> {
        if !self.plugin_dir.exists() {
            tracing::warn!("Plugin directory does not exist: {:?}", self.plugin_dir);
            return Ok(());
        }
        
        let mut entries = tokio::fs::read_dir(&self.plugin_dir).await?;
        
        while let Some(entry) = entries.next_entry().await? {
            let path = entry.path();
            
            if let Some(ext) = path.extension() {
                let is_plugin = matches!(ext.to_str(), Some("dll" | "so" | "dylib"));
                
                if is_plugin {
                    match self.load_plugin(&path).await {
                        Ok(name) => tracing::info!("Loaded plugin v2: {}", name),
                        Err(e) => tracing::warn!("Failed to load plugin {:?}: {}", path, e),
                    }
                }
            }
        }
        
        Ok(())
    }
    
    async fn load_plugin(&mut self, path: &std::path::Path) -> Result<String> {
        let library = unsafe { libloading::Library::new(path) }?;
        
        // Load v2 functions
        let negotiate_func: PluginNegotiateVersionFunc = unsafe {
            *library.get(b"plugin_negotiate_version\0")?
        };
        
        // Check version compatibility
        let compat = unsafe { negotiate_func(2) };
        match compat {
            VersionCompat::Compatible | VersionCompat::ForwardCompat | VersionCompat::BackwardCompat => {
                tracing::info!("Plugin version compatible");
            }
            _ => return Err(anyhow!("Plugin version incompatible")),
        }
        
        let init_func: PluginInitFunc = unsafe {
            *library.get(b"plugin_init\0")?
        };
        let info_func: PluginInfoFunc = unsafe {
            *library.get(b"plugin_info\0")?
        };
        let create_func: PluginCreateFunc = unsafe {
            *library.get(b"plugin_create\0")?
        };
        let destroy_func: PluginDestroyFunc = unsafe {
            *library.get(b"plugin_destroy\0")?
        };
        let process_func: PluginProcessFunc = unsafe {
            *library.get(b"plugin_process\0")?
        };
        
        let free_result_func: Result<PluginFreeResultFunc, _> = unsafe {
            library.get(b"plugin_free_result\0").map(|f| *f)
        };
        
        let shutdown_func: Result<PluginShutdownFunc, _> = unsafe {
            library.get(b"plugin_shutdown\0").map(|f| *f)
        };
        
        // Initialize plugin with context
        let ctx_ffi = self.context.to_ffi();
        let init_result = unsafe { init_func(&ctx_ffi as *const _ as ContextHandle) };
        if init_result != 0 {
            return Err(anyhow!("Plugin init failed with code {}", init_result));
        }
        
        // Get plugin info
        let info_raw = unsafe { info_func() };
        if info_raw.is_null() {
            return Err(anyhow!("Plugin returned null info"));
        }
        
        let info = unsafe { &*info_raw };
        
        let name = unsafe { CStr::from_ptr(info.name) }
            .to_string_lossy()
            .to_string();
        
        let metadata = PluginMetadataV2 {
            name: name.clone(),
            version: unsafe { CStr::from_ptr(info.version) }.to_string_lossy().to_string(),
            description: unsafe { CStr::from_ptr(info.description) }.to_string_lossy().to_string(),
            author: unsafe { CStr::from_ptr(info.author) }.to_string_lossy().to_string(),
            license: unsafe { CStr::from_ptr(info.license) }.to_string_lossy().to_string(),
            url: unsafe { CStr::from_ptr(info.url) }.to_string_lossy().to_string(),
            capabilities: decode_capabilities_v2(info.capabilities),
            min_kmer_size: info.min_kmer_size,
            max_kmer_size: info.max_kmer_size,
            max_memory_mb: info.max_memory_mb,
            recommended_threads: info.recommended_threads,
        };
        
        let loaded = LoadedPluginV2 {
            library,
            info: metadata,
            negotiate_func,
            init_func,
            info_func,
            create_func,
            destroy_func,
            process_func,
            free_result_func: free_result_func.ok(),
            shutdown_func: shutdown_func.ok(),
        };
        
        self.loaded_plugins.insert(name.clone(), loaded);
        
        Ok(name)
    }
    
    pub fn list_plugins(&self) -> Vec<PluginMetadataV2> {
        self.loaded_plugins.values()
            .map(|p| p.info.clone())
            .collect()
    }
}

fn decode_capabilities_v2(flags: u64) -> Vec<String> {
    let mut caps = Vec::new();
    
    if flags & 0x1 != 0 { caps.push("fastq_input".to_string()); }
    if flags & 0x2 != 0 { caps.push("fasta_input".to_string()); }
    if flags & 0x4 != 0 { caps.push("bam_input".to_string()); }
    if flags & 0x8 != 0 { caps.push("cram_input".to_string()); }
    if flags & 0x10 != 0 { caps.push("vcf_input".to_string()); }
    if flags & 0x100 != 0 { caps.push("kmer_output".to_string()); }
    if flags & (1 << 32) != 0 { caps.push("streaming".to_string()); }
    if flags & (1 << 33) != 0 { caps.push("parallel".to_string()); }
    if flags & (1 << 34) != 0 { caps.push("gpu_accelerated".to_string()); }
    
    caps
}
