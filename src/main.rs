#[cfg(not(test))]
mod ffi;

#[cfg(not(test))]
use ffi::GenomicEngine;

fn main() {
    #[cfg(not(test))]
    {
        println!("🧬 GenomicStreamEngine - High-performance genomic data processing");
        println!("================================================================\n");

        // Create engine with k-mer size of 5
        let mut engine = match GenomicEngine::new(5) {
            Some(e) => {
                println!("✓ Engine created successfully with k=5");
                e
            }
            None => {
                eprintln!("✗ Failed to create engine");
                return;
            }
        };

        // Load FASTQ file
        let filename = "sample.fastq";
        println!("\n📂 Loading FASTQ file: {}", filename);
        match engine.load_fastq(filename) {
            Ok(_) => {
                println!("✓ FASTQ file loaded successfully");
            }
            Err(e) => {
                eprintln!("✗ Failed to load FASTQ file: {}", e);
                eprintln!("  Make sure 'sample.fastq' exists in the current directory");
                return;
            }
        }

        // Print statistics
        println!("\n📊 Statistics:");
        println!("  Reads loaded: {}", engine.read_count());
        println!("  Index size: {}", engine.index_size());

        // Perform queries
        println!("\n🔍 Performing queries:");
        
        let queries = vec!["ACTGT", "TTTAA", "ACGAT"];
        
        for pattern in queries {
            print!("  Pattern '{}': ", pattern);
            match engine.query(pattern) {
                Some(matches) => {
                    println!("{} matches found", matches.len());
                    for m in matches.iter().take(5) {
                        println!("    - Read #{} at position {}", m.read_id, m.position);
                    }
                    if matches.len() > 5 {
                        println!("    ... and {} more", matches.len() - 5);
                    }
                }
                None => println!("no matches"),
            }
        }

        println!("\n✓ Processing complete");
    }
    
    #[cfg(test)]
    {
        println!("Running in test mode - main function does nothing");
    }
}
