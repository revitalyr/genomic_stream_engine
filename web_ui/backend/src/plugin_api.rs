use anyhow::{Result, anyhow};
use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::ffi::{c_char, c_void, CStr, CString};
use std::sync::Arc;

// FFI types matching C++ plugin API
#[repr(C)]
pub struct PluginInfo {
    pub api_version: u32,
    pub name: *const c_char,
    pub version: *const c_char,
    pub description: *const c_char,
    pub author: *const c_char,
    pub capabilities: u32,
    pub min_kmer_size: u32,
    pub max_kmer_size: u32,
}

#[repr(C)]
pub struct ProcessResult {
    pub success: i32,
    pub error_message: *const c_char,
    pub output_data: *const c_void,
    pub output_size: usize,
    pub format: u32,
}

pub type PluginHandle = *mut c_void;

// Plugin function types
type PluginInfoFunc = unsafe extern "C" fn() -> *const PluginInfo;
type PluginCreateFunc = unsafe extern "C" fn() -> PluginHandle;
type PluginDestroyFunc = unsafe extern "C" fn(handle: PluginHandle);
type PluginProcessFunc = unsafe extern "C" fn(handle: PluginHandle, input: *const c_void) -> ProcessResult;
type PluginFreeResultFunc = unsafe extern "C" fn(result: *mut ProcessResult);

// Rust representations
#[derive(Debug, Clone, Serialize)]
pub struct PluginMetadata {
    pub name: String,
    pub version: String,
    pub description: String,
    pub author: String,
    pub capabilities: Vec<String>,
    pub min_kmer_size: u32,
    pub max_kmer_size: u32,
}

#[derive(Debug, Deserialize)]
pub struct ProcessRequest {
    pub plugin_name: String,
    pub input_file: Option<String>,
    pub options: HashMap<String, serde_json::Value>,
}

#[derive(Debug, Serialize)]
pub struct ProcessResponse {
    pub success: bool,
    pub data: serde_json::Value,
    pub error: Option<String>,
}

// Plugin manager
pub struct PluginManager {
    plugin_dir: std::path::PathBuf,
    loaded_plugins: HashMap<String, LoadedPlugin>,
}

struct LoadedPlugin {
    #[allow(dead_code)]
    library: libloading::Library,
    info: PluginMetadata,
    info_func: PluginInfoFunc,
    create_func: PluginCreateFunc,
    destroy_func: PluginDestroyFunc,
    process_func: PluginProcessFunc,
    free_result_func: Option<PluginFreeResultFunc>,
}

impl PluginManager {
    pub async fn new(plugin_dir: &str) -> Result<Self> {
        let mut manager = Self {
            plugin_dir: std::path::PathBuf::from(plugin_dir),
            loaded_plugins: HashMap::new(),
        };
        
        // Discover and load plugins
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
                let is_plugin = match ext.to_str() {
                    Some("dll") | Some("so") | Some("dylib") => true,
                    _ => false,
                };
                
                if is_plugin {
                    match self.load_plugin(&path).await {
                        Ok(name) => tracing::info!("Loaded plugin: {}", name),
                        Err(e) => tracing::warn!("Failed to load plugin {:?}: {}", path, e),
                    }
                }
            }
        }
        
        Ok(())
    }
    
    async fn load_plugin(&mut self, path: &std::path::Path) -> Result<String> {
        let library = unsafe { libloading::Library::new(path) }?;
        
        // Load function symbols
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
        
        // Get plugin info
        let info_raw = unsafe { info_func() };
        if info_raw.is_null() {
            return Err(anyhow!("Plugin returned null info"));
        }
        
        let info = unsafe { &*info_raw };
        
        let name = unsafe { CStr::from_ptr(info.name) }
            .to_string_lossy()
            .to_string();
        let version = unsafe { CStr::from_ptr(info.version) }
            .to_string_lossy()
            .to_string();
        let description = unsafe { CStr::from_ptr(info.description) }
            .to_string_lossy()
            .to_string();
        let author = unsafe { CStr::from_ptr(info.author) }
            .to_string_lossy()
            .to_string();
        
        let capabilities = decode_capabilities(info.capabilities);
        
        let metadata = PluginMetadata {
            name: name.clone(),
            version,
            description,
            author,
            capabilities,
            min_kmer_size: info.min_kmer_size,
            max_kmer_size: info.max_kmer_size,
        };
        
        let loaded = LoadedPlugin {
            library,
            info: metadata,
            info_func,
            create_func,
            destroy_func,
            process_func,
            free_result_func: free_result_func.ok(),
        };
        
        self.loaded_plugins.insert(name.clone(), loaded);
        
        Ok(name)
    }
    
    pub async fn list_plugins(&self) -> Result<Vec<PluginMetadata>> {
        Ok(self.loaded_plugins.values()
            .map(|p| p.info.clone())
            .collect())
    }
    
    pub async fn get_plugin(&self, name: &str) -> Option<PluginMetadata> {
        self.loaded_plugins.get(name).map(|p| p.info.clone())
    }
    
    pub async fn process(&self, req: ProcessRequest) -> Result<ProcessResponse> {
        let plugin = self.loaded_plugins.get(&req.plugin_name)
            .ok_or_else(|| anyhow!("Plugin '{}' not found", req.plugin_name))?;
        
        // Create plugin instance
        let handle = unsafe { (plugin.create_func)() };
        if handle.is_null() {
            return Err(anyhow!("Failed to create plugin instance"));
        }
        
        // Prepare input data (simplified)
        // In real implementation, this would create proper InputData struct
        
        // For now, return mock result
        let result = ProcessResponse {
            success: true,
            data: serde_json::json!({
                "plugin": req.plugin_name,
                "file": req.input_file,
                "message": "Processing completed (mock)"
            }),
            error: None,
        };
        
        // Clean up
        unsafe { (plugin.destroy_func)(handle) };
        
        Ok(result)
    }
}

fn decode_capabilities(flags: u32) -> Vec<String> {
    let mut caps = Vec::new();
    
    if flags & 0x1 != 0 { caps.push("fastq_input".to_string()); }
    if flags & 0x2 != 0 { caps.push("fasta_input".to_string()); }
    if flags & 0x4 != 0 { caps.push("bam_input".to_string()); }
    if flags & 0x8 != 0 { caps.push("vcf_input".to_string()); }
    if flags & 0x10 != 0 { caps.push("kmer_output".to_string()); }
    if flags & 0x20 != 0 { caps.push("alignment_output".to_string()); }
    if flags & 0x40 != 0 { caps.push("coverage_output".to_string()); }
    if flags & 0x80 != 0 { caps.push("stats_output".to_string()); }
    if flags & 0x100 != 0 { caps.push("json_export".to_string()); }
    if flags & 0x200 != 0 { caps.push("binary_export".to_string()); }
    
    caps
}
