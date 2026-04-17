mod ffi;
mod generate;
mod plugin_cli;

use clap::{Parser, Subcommand};
use std::path::PathBuf;

use ffi::GenomicEngine;

#[derive(Parser)]
#[command(name = "genomic-stream-engine")]
#[command(about = "High-performance genomic data processing engine")]
#[command(version)]
struct Cli {
    #[command(subcommand)]
    command: Commands,
}

#[derive(Subcommand)]
enum Commands {
    /// Query k-mer index
    Query {
        /// Input FASTQ file
        #[arg(short, long)]
        input: String,
        /// k-mer pattern to search
        pattern: String,
        /// k-mer size for indexing
        #[arg(short, long, default_value = "5")]
        kmer_size: u32,
    },
    /// Generate synthetic test data
    Generate {
        #[command(subcommand)]
        data_type: GenerateType,
    },
    /// List available plugins
    Plugins {
        /// Show detailed info
        #[arg(short, long)]
        verbose: bool,
    },
    /// Run a plugin
    Run {
        /// Plugin name
        plugin: String,
        /// Input file
        #[arg(short, long)]
        input: String,
        /// Output file (optional)
        #[arg(short, long)]
        output: Option<String>,
        /// Plugin options (key=value pairs)
        #[arg(short, long)]
        option: Vec<String>,
    },
    /// Process file with auto-detected plugin
    Process {
        /// Input file
        file: String,
        /// k-mer size (for FASTQ)
        #[arg(short, long, default_value = "31")]
        kmer_size: u32,
        /// Output format
        #[arg(short, long, value_enum, default_value = "json")]
        format: OutputFormat,
    },
    /// Start web server
    Web {
        /// Port to listen on
        #[arg(short, long, default_value = "3000")]
        port: u16,
        /// Host address
        #[arg(short, long, default_value = "0.0.0.0")]
        host: String,
    },
    /// Launch Qt GUI
    Gui,
}

#[derive(Subcommand)]
enum GenerateType {
    /// Generate FASTQ file
    Fastq {
        /// Output file path
        #[arg(short, long, default_value = "generated.fastq")]
        output: String,
        /// Number of reads
        #[arg(short, long, default_value = "1000")]
        count: usize,
        /// Read length
        #[arg(short, long, default_value = "150")]
        length: usize,
        /// GC content bias (0.0 - 1.0)
        #[arg(short, long, default_value = "0.5")]
        gc_bias: f64,
        /// Error rate
        #[arg(long, default_value = "0.001")]
        error_rate: f64,
        /// Random seed
        #[arg(short, long, default_value = "42")]
        seed: u32,
        /// Generate paired-end reads
        #[arg(long)]
        paired: bool,
    },
    /// Generate BAM/SAM alignment file
    Bam {
        /// Output file path
        #[arg(short, long, default_value = "generated.sam")]
        output: String,
        /// Number of reads
        #[arg(short, long, default_value = "10000")]
        count: usize,
        /// Read length
        #[arg(short, long, default_value = "150")]
        length: usize,
        /// Target coverage
        #[arg(short, long, default_value = "30")]
        coverage: f64,
        /// Random seed
        #[arg(short, long, default_value = "42")]
        seed: u32,
    },
    /// Generate VCF variant file
    Vcf {
        /// Output file path
        #[arg(short, long, default_value = "generated.vcf")]
        output: String,
        /// Number of variants
        #[arg(short, long, default_value = "10000")]
        count: usize,
        /// Ti/Tv ratio
        #[arg(short, long, default_value = "2.0")]
        titv: f64,
        /// Random seed
        #[arg(short, long, default_value = "42")]
        seed: u32,
    },
    /// Generate reference sequence
    Ref {
        /// Output file path
        #[arg(short, long, default_value = "reference.fa")]
        output: String,
        /// Sequence length
        #[arg(short, long, default_value = "1000000")]
        length: usize,
        /// GC content
        #[arg(short, long, default_value = "0.5")]
        gc: f64,
        /// Random seed
        #[arg(short, long, default_value = "42")]
        seed: u32,
    },
}

#[derive(Clone, Debug, clap::ValueEnum)]
enum OutputFormat {
    Json,
    Binary,
    Text,
}

fn main() {
    let cli = Cli::parse();

    match cli.command {
        Commands::Query { input, pattern, kmer_size } => {
            run_query(&input, &pattern, kmer_size);
        }
        Commands::Generate { data_type } => {
            run_generate(data_type);
        }
        Commands::Plugins { verbose } => {
            list_plugins(verbose);
        }
        Commands::Run { plugin, input, output, option } => {
            run_plugin(&plugin, &input, output.as_deref(), &option);
        }
        Commands::Process { file, kmer_size, format } => {
            process_file(&file, kmer_size, format);
        }
        Commands::Web { port, host } => {
            start_web_server(&host, port);
        }
        Commands::Gui => {
            launch_gui();
        }
    }
}

fn run_query(input: &str, pattern: &str, kmer_size: u32) {
    println!("🧬 Genomic Stream Engine - Query Mode");
    println!("======================================");
    println!("Input file: {}", input);
    println!("Pattern: {}", pattern);
    println!("k-mer size: {}\n", kmer_size);

    let mut engine = match GenomicEngine::new(kmer_size) {
        Some(e) => e,
        None => {
            eprintln!("✗ Failed to create engine");
            std::process::exit(1);
        }
    };

    match engine.load_fastq(input) {
        Ok(_) => println!("✓ Loaded {} reads", engine.read_count()),
        Err(e) => {
            eprintln!("✗ Failed to load: {}", e);
            std::process::exit(1);
        }
    }

    match engine.query(pattern) {
        Some(matches) => {
            println!("✓ Found {} matches", matches.len());
            for m in matches.iter().take(10) {
                println!("  Read #{} at position {}", m.read_id, m.position);
            }
            if matches.len() > 10 {
                println!("  ... and {} more", matches.len() - 10);
            }
        }
        None => {
            println!("✗ No matches found");
        }
    }
}

fn run_generate(data_type: GenerateType) {
    match data_type {
        GenerateType::Fastq { output, count, length, gc_bias, error_rate, seed, paired } => {
            println!("🧬 Generating FASTQ file: {}", output);
            println!("  Reads: {}", count);
            println!("  Length: {}", length);
            println!("  GC bias: {}", gc_bias);
            println!("  Error rate: {}", error_rate);
            println!("  Seed: {}", seed);
            println!("  Paired-end: {}", paired);
            
            // Call C++ generator or built-in Rust generator
            match generate::generate_fastq(&output, count, length, gc_bias, error_rate, seed, paired) {
                Ok(_) => println!("✓ Generated {} reads to {}", count, output),
                Err(e) => eprintln!("✗ Generation failed: {}", e),
            }
        }
        GenerateType::Bam { output, count, length, coverage, seed } => {
            println!("🧬 Generating BAM/SAM file: {}", output);
            println!("  Reads: {}", count);
            println!("  Length: {}", length);
            println!("  Coverage: {}", coverage);
            println!("  Seed: {}", seed);
            
            match generate::generate_bam(&output, count, length, coverage, seed) {
                Ok(_) => println!("✓ Generated {} alignments to {}", count, output),
                Err(e) => eprintln!("✗ Generation failed: {}", e),
            }
        }
        GenerateType::Vcf { output, count, titv, seed } => {
            println!("🧬 Generating VCF file: {}", output);
            println!("  Variants: {}", count);
            println!("  Ti/Tv: {}", titv);
            println!("  Seed: {}", seed);
            
            match generate::generate_vcf(&output, count, titv, seed) {
                Ok(_) => println!("✓ Generated {} variants to {}", count, output),
                Err(e) => eprintln!("✗ Generation failed: {}", e),
            }
        }
        GenerateType::Ref { output, length, gc, seed } => {
            println!("🧬 Generating reference: {}", output);
            println!("  Length: {}", length);
            println!("  GC content: {}", gc);
            println!("  Seed: {}", seed);
            
            match generate::generate_reference(&output, length, gc, seed) {
                Ok(_) => println!("✓ Generated reference sequence ({} bp)", length),
                Err(e) => eprintln!("✗ Generation failed: {}", e),
            }
        }
    }
}

fn list_plugins(verbose: bool) {
    println!("🔌 Available Plugins");
    println!("====================");
    
    // List plugins from plugin registry
    plugin_cli::list_plugins(verbose);
}

fn run_plugin(plugin: &str, input: &str, output: Option<&str>, options: &[String]) {
    println!("🔌 Running plugin: {}", plugin);
    println!("  Input: {}", input);
    if let Some(out) = output {
        println!("  Output: {}", out);
    }
    
    plugin_cli::run_plugin(plugin, input, output, options);
}

fn process_file(file: &str, kmer_size: u32, format: OutputFormat) {
    println!("📂 Processing: {}", file);
    
    let path = PathBuf::from(file);
    let ext = path.extension()
        .and_then(|e| e.to_str())
        .unwrap_or("")
        .to_lowercase();
    
    match ext.as_str() {
        "fastq" | "fq" => {
            println!("  Detected: FASTQ file");
            run_query(file, "ACTG", kmer_size);
        }
        "bam" | "sam" => {
            println!("  Detected: BAM/SAM file");
            run_plugin("htslib_coverage", file, None, &[]);
        }
        "vcf" => {
            println!("  Detected: VCF file");
            run_plugin("vcf_stats", file, None, &[]);
        }
        "fasta" | "fa" => {
            println!("  Detected: FASTA file");
            run_plugin("seqan_kmer", file, None, &[]);
        }
        _ => {
            eprintln!("✗ Unknown file type: {}", ext);
        }
    }
}

fn start_web_server(host: &str, port: u16) {
    println!("🌐 Starting web server on {}:{}", host, port);
    println!("  Press Ctrl+C to stop");
    
    // This would spawn the web_ui/backend process
    // For now, just print instructions
    println!("\n  To start the web server:");
    println!("  cd web_ui/backend && cargo run");
}

fn launch_gui() {
    println!("🖥️  Launching Qt GUI...");
    
    // This would launch the Qt GUI executable
    // For now, just print instructions
    println!("\n  To build and run the GUI:");
    println!("  cd qt_gui && cmake -B build && cmake --build build");
    println!("  ./build/qt_gui");
}
