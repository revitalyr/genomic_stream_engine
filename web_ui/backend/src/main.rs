use anyhow::Result;
use axum::{
    extract::{Multipart, Path, Query, State},
    http::StatusCode,
    response::{IntoResponse, Json},
    routing::{get, post},
    Router,
};
use serde::{Deserialize, Serialize};
use std::sync::Arc;
use std::collections::HashMap;
use std::process::Command;
use tempfile::NamedTempFile;
use tokio::fs;
use tokio::io::AsyncWriteExt;
use tower_http::cors::{Any, CorsLayer};
use tower_http::services::ServeDir;
use tracing::{info, warn, error};
use uuid::Uuid;

mod plugin_api;
mod plugin_api_v2;
use plugin_api::{PluginManager, ProcessRequest, ProcessResult};
use plugin_api_v2::PluginManagerV2;

// Request/Response types
#[derive(Debug, Serialize)]
struct ApiResponse<T> {
    success: bool,
    data: Option<T>,
    error: Option<String>,
}

#[derive(Debug, Deserialize)]
struct GenerateRequest {
    #[serde(rename = "type")]
    data_type: String,
    count: usize,
    seed: Option<u32>,
    length: Option<usize>,
}

#[derive(Debug, Serialize)]
struct GenerateResponse {
    job_id: String,
    message: String,
}

#[derive(Debug, Deserialize)]
struct ProcessRequestWeb {
    plugin: String,
    options: Option<HashMap<String, serde_json::Value>>,
}

#[derive(Debug, Serialize)]
struct PluginInfo {
    name: String,
    version: String,
    description: String,
    capabilities: Vec<String>,
}

#[derive(Debug, Serialize, Clone)]
struct JobStatus {
    job_id: String,
    status: String,
    progress: f32,
    result: Option<serde_json::Value>,
    error: Option<String>,
}

// App state
struct AppState {
    plugin_manager: Arc<tokio::sync::Mutex<PluginManager>>,
    jobs: Arc<tokio::sync::Mutex<HashMap<String, JobStatus>>>,
    uploads_dir: std::path::PathBuf,
}

#[tokio::main]
async fn main() -> Result<()> {
    // Initialize tracing
    tracing_subscriber::fmt()
        .with_env_filter(tracing_subscriber::EnvFilter::from_default_env())
        .init();

    info!("Starting Genomic Stream Engine Web Backend");

    // Create upload directory
    let uploads_dir = std::env::current_dir()?.join("uploads");
    fs::create_dir_all(&uploads_dir).await?;

    // Initialize plugin manager
    let plugin_manager = Arc::new(tokio::sync::Mutex::new(
        PluginManager::new("./plugins").await?
    ));

    let app_state = Arc::new(AppState {
        plugin_manager,
        jobs: Arc::new(tokio::sync::Mutex::new(HashMap::new())),
        uploads_dir,
    });

    // CORS configuration
    let cors = CorsLayer::new()
        .allow_origin(Any)
        .allow_methods(Any)
        .allow_headers(Any);

    // Build router
    let app = Router::new()
        // Health check
        .route("/health", get(health_check))
        // Plugin management
        .route("/api/plugins", get(list_plugins))
        .route("/api/plugins/:name", get(get_plugin))
        // File upload
        .route("/api/upload", post(upload_file))
        // Data generation
        .route("/api/generate/fastq", post(generate_fastq))
        .route("/api/generate/bam", post(generate_bam))
        .route("/api/generate/vcf", post(generate_vcf))
        // Processing
        .route("/api/process/kmer", post(process_kmer))
        .route("/api/process/coverage", post(process_coverage))
        .route("/api/process/alignment", post(process_alignment))
        .route("/api/process/variants", post(process_variants))
        // Job status
        .route("/api/jobs/:id", get(get_job_status))
        // Serve static files (frontend)
        .fallback_service(ServeDir::new("../frontend"))
        .layer(cors)
        .layer(tower_http::trace::TraceLayer::new_for_http())
        .with_state(app_state);

    let listener = tokio::net::TcpListener::bind("0.0.0.0:3000").await?;
    info!("Server listening on http://0.0.0.0:3000");
    
    axum::serve(listener, app).await?;
    
    Ok(())
}

async fn health_check() -> impl IntoResponse {
    Json(ApiResponse {
        success: true,
        data: Some(serde_json::json!({"status": "healthy"})),
        error: None,
    })
}

async fn list_plugins(
    State(state): State<Arc<AppState>>,
) -> impl IntoResponse {
    let manager = state.plugin_manager.lock().await;
    
    match manager.list_plugins().await {
        Ok(plugins) => {
            let plugin_infos: Vec<PluginInfo> = plugins.into_iter().map(|p| {
                PluginInfo {
                    name: p.name,
                    version: p.version,
                    description: p.description,
                    capabilities: p.capabilities,
                }
            }).collect();
            
            Json(ApiResponse {
                success: true,
                data: Some(plugin_infos),
                error: None,
            })
        }
        Err(e) => {
            Json(ApiResponse {
                success: false,
                data: None,
                error: Some(e.to_string()),
            })
        }
    }
}

async fn get_plugin(
    State(state): State<Arc<AppState>>,
    Path(name): Path<String>,
) -> impl IntoResponse {
    let manager = state.plugin_manager.lock().await;
    
    match manager.get_plugin(&name).await {
        Some(plugin) => Json(ApiResponse {
            success: true,
            data: Some(plugin),
            error: None,
        }),
        None => Json(ApiResponse {
            success: false,
            data: None,
            error: Some(format!("Plugin '{}' not found", name)),
        }),
    }
}

async fn upload_file(
    State(state): State<Arc<AppState>>,
    mut multipart: Multipart,
) -> impl IntoResponse {
    let mut file_path = None;
    let mut original_name = None;
    
    while let Some(mut field) = multipart.next_field().await.unwrap() {
        let name = field.name().unwrap_or("unknown").to_string();
        
        if name == "file" {
            original_name = field.file_name().map(|s| s.to_string());
            
            // Generate unique filename
            let id = Uuid::new_v4().to_string();
            let ext = original_name
                .as_ref()
                .and_then(|n| n.rfind('.').map(|i| &n[i..]))
                .unwrap_or("");
            
            let filename = format!("{}{}", id, ext);
            let filepath = state.uploads_dir.join(&filename);
            
            // Write file
            let data = field.bytes().await.unwrap();
            let mut file = fs::File::create(&filepath).await.unwrap();
            file.write_all(&data).await.unwrap();
            
            file_path = Some(filepath);
        }
    }
    
    match file_path {
        Some(path) => {
            let job_id = Uuid::new_v4().to_string();
            Json(ApiResponse {
                success: true,
                data: Some(serde_json::json!({
                    "job_id": job_id,
                    "file_path": path.to_string_lossy(),
                    "original_name": original_name,
                })),
                error: None,
            })
        }
        None => Json(ApiResponse {
            success: false,
            data: None,
            error: Some("No file uploaded".to_string()),
        }),
    }
}

async fn generate_fastq(
    State(state): State<Arc<AppState>>,
    Json(req): Json<GenerateRequest>,
) -> impl IntoResponse {
    let job_id = Uuid::new_v4().to_string();
    let output_file = state.uploads_dir.join(format!("{}.fastq", job_id));

    // Create job status
    let status = JobStatus {
        job_id: job_id.clone(),
        status: "processing".to_string(),
        progress: 0.0,
        result: None,
        error: None,
    };
    state.jobs.lock().await.insert(job_id.clone(), status);

    // Spawn background task to run generation
    let state_clone = state.clone();
    let job_id_clone = job_id.clone();
    tokio::spawn(async move {
        let count = req.count;
        let length = req.length.unwrap_or(150);
        let seed = req.seed.unwrap_or(42);

        // Update progress
        {
            let mut jobs = state_clone.jobs.lock().await;
            if let Some(status) = jobs.get_mut(&job_id_clone) {
                status.progress = 0.2;
            }
        }

        // Run C++ generator
        let generator_path = "../../build/data_generators/bin/Release/generator_cli.exe";
        let result = Command::new(generator_path)
            .arg("generate-fastq")
            .arg("-o")
            .arg(&output_file)
            .arg("-n")
            .arg(&count.to_string())
            .arg("-l")
            .arg(&length.to_string())
            .arg("-s")
            .arg(&seed.to_string())
            .output();

        match result {
            Ok(output) => {
                let mut jobs = state_clone.jobs.lock().await;
                if let Some(status) = jobs.get_mut(&job_id_clone) {
                    if output.status.success() {
                        status.status = "completed".to_string();
                        status.progress = 1.0;
                        status.result = Some(serde_json::json!({
                            "file_path": output_file.to_string_lossy(),
                            "output": String::from_utf8_lossy(&output.stdout).to_string()
                        }));
                    } else {
                        status.status = "failed".to_string();
                        status.error = Some(format!("Generator failed: {}", String::from_utf8_lossy(&output.stderr)));
                    }
                }
            }
            Err(e) => {
                let mut jobs = state_clone.jobs.lock().await;
                if let Some(status) = jobs.get_mut(&job_id_clone) {
                    status.status = "failed".to_string();
                    status.error = Some(format!("Failed to run generator: {}", e));
                }
            }
        }
    });

    Json(ApiResponse {
        success: true,
        data: Some(GenerateResponse {
            job_id,
            message: "FASTQ generation started".to_string(),
        }),
        error: None,
    })
}

async fn generate_bam(
    State(state): State<Arc<AppState>>,
    Json(req): Json<GenerateRequest>,
) -> impl IntoResponse {
    let job_id = Uuid::new_v4().to_string();
    let output_file = state.uploads_dir.join(format!("{}.sam", job_id));

    let status = JobStatus {
        job_id: job_id.clone(),
        status: "processing".to_string(),
        progress: 0.0,
        result: None,
        error: None,
    };
    state.jobs.lock().await.insert(job_id.clone(), status);

    let state_clone = state.clone();
    let job_id_clone = job_id.clone();
    tokio::spawn(async move {
        let count = req.count;
        let length = req.length.unwrap_or(150);
        let seed = req.seed.unwrap_or(42);

        let generator_path = "../../build/data_generators/bin/Release/generator_cli.exe";
        let result = Command::new(generator_path)
            .arg("generate-bam")
            .arg("-o")
            .arg(&output_file)
            .arg("-n")
            .arg(&count.to_string())
            .arg("-l")
            .arg(&length.to_string())
            .arg("-s")
            .arg(&seed.to_string())
            .output();

        match result {
            Ok(output) => {
                let mut jobs = state_clone.jobs.lock().await;
                if let Some(status) = jobs.get_mut(&job_id_clone) {
                    if output.status.success() {
                        status.status = "completed".to_string();
                        status.progress = 1.0;
                        status.result = Some(serde_json::json!({
                            "file_path": output_file.to_string_lossy(),
                            "output": String::from_utf8_lossy(&output.stdout).to_string()
                        }));
                    } else {
                        status.status = "failed".to_string();
                        status.error = Some(format!("Generator failed: {}", String::from_utf8_lossy(&output.stderr)));
                    }
                }
            }
            Err(e) => {
                let mut jobs = state_clone.jobs.lock().await;
                if let Some(status) = jobs.get_mut(&job_id_clone) {
                    status.status = "failed".to_string();
                    status.error = Some(format!("Failed to run generator: {}", e));
                }
            }
        }
    });

    Json(ApiResponse {
        success: true,
        data: Some(GenerateResponse {
            job_id,
            message: "BAM generation started".to_string(),
        }),
        error: None,
    })
}

async fn generate_vcf(
    State(state): State<Arc<AppState>>,
    Json(req): Json<GenerateRequest>,
) -> impl IntoResponse {
    let job_id = Uuid::new_v4().to_string();
    let output_file = state.uploads_dir.join(format!("{}.vcf", job_id));

    let status = JobStatus {
        job_id: job_id.clone(),
        status: "processing".to_string(),
        progress: 0.0,
        result: None,
        error: None,
    };
    state.jobs.lock().await.insert(job_id.clone(), status);

    let state_clone = state.clone();
    let job_id_clone = job_id.clone();
    tokio::spawn(async move {
        let count = req.count;
        let seed = req.seed.unwrap_or(42);

        let generator_path = "../../build/data_generators/bin/Release/generator_cli.exe";
        let result = Command::new(generator_path)
            .arg("generate-vcf")
            .arg("-o")
            .arg(&output_file)
            .arg("-n")
            .arg(&count.to_string())
            .arg("-s")
            .arg(&seed.to_string())
            .output();

        match result {
            Ok(output) => {
                let mut jobs = state_clone.jobs.lock().await;
                if let Some(status) = jobs.get_mut(&job_id_clone) {
                    if output.status.success() {
                        status.status = "completed".to_string();
                        status.progress = 1.0;
                        status.result = Some(serde_json::json!({
                            "file_path": output_file.to_string_lossy(),
                            "output": String::from_utf8_lossy(&output.stdout).to_string()
                        }));
                    } else {
                        status.status = "failed".to_string();
                        status.error = Some(format!("Generator failed: {}", String::from_utf8_lossy(&output.stderr)));
                    }
                }
            }
            Err(e) => {
                let mut jobs = state_clone.jobs.lock().await;
                if let Some(status) = jobs.get_mut(&job_id_clone) {
                    status.status = "failed".to_string();
                    status.error = Some(format!("Failed to run generator: {}", e));
                }
            }
        }
    });

    Json(ApiResponse {
        success: true,
        data: Some(GenerateResponse {
            job_id,
            message: "VCF generation started".to_string(),
        }),
        error: None,
    })
}

async fn process_kmer(
    State(state): State<Arc<AppState>>,
    Json(req): Json<ProcessRequestWeb>,
) -> impl IntoResponse {
    process_with_plugin(state, "seqan_kmer", req).await
}

async fn process_coverage(
    State(state): State<Arc<AppState>>,
    Json(req): Json<ProcessRequestWeb>,
) -> impl IntoResponse {
    process_with_plugin(state, "htslib_coverage", req).await
}

async fn process_alignment(
    State(state): State<Arc<AppState>>,
    Json(req): Json<ProcessRequestWeb>,
) -> impl IntoResponse {
    process_with_plugin(state, "seqan_alignment", req).await
}

async fn process_variants(
    State(state): State<Arc<AppState>>,
    Json(req): Json<ProcessRequestWeb>,
) -> impl IntoResponse {
    process_with_plugin(state, "vcf_stats", req).await
}

async fn process_with_plugin(
    state: Arc<AppState>,
    plugin_name: &str,
    req: ProcessRequestWeb,
) -> impl IntoResponse {
    let manager = state.plugin_manager.lock().await;
    
    let process_req = plugin_api::ProcessRequest {
        plugin_name: plugin_name.to_string(),
        input_file: req.options.as_ref()
            .and_then(|o| o.get("file"))
            .and_then(|v| v.as_str())
            .map(|s| s.to_string()),
        options: req.options.unwrap_or_default(),
    };
    
    match manager.process(process_req).await {
        Ok(result) => Json(ApiResponse {
            success: true,
            data: Some(result.data),
            error: None,
        }),
        Err(e) => Json(ApiResponse {
            success: false,
            data: None,
            error: Some(e.to_string()),
        }),
    }
}

async fn get_job_status(
    State(state): State<Arc<AppState>>,
    Path(id): Path<String>,
) -> impl IntoResponse {
    let jobs = state.jobs.lock().await;

    match jobs.get(&id) {
        Some(status) => Json(ApiResponse {
            success: true,
            data: Some(status.clone()),
            error: None,
        }),
        None => Json(ApiResponse {
            success: false,
            data: None,
            error: Some("Job not found".to_string()),
        }),
    }
}
