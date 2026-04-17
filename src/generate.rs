use std::fs::File;
use std::io::Write;

/// Generate synthetic FASTQ data
pub fn generate_fastq(
    output: &str,
    count: usize,
    length: usize,
    gc_bias: f64,
    error_rate: f64,
    seed: u32,
    paired: bool,
) -> Result<(), Box<dyn std::error::Error>> {
    let mut file = File::create(output)?;
    
    // Simple random generator (not cryptographically secure, but fine for testing)
    let mut rng = SimpleRng::new(seed);
    
    for i in 0..count {
        // Generate read ID
        let read_id = format!("@read_{}/{}", i, if paired { "1" } else { "1" });
        
        // Generate sequence with GC bias
        let sequence = generate_sequence(&mut rng, length, gc_bias);
        
        // Introduce errors
        let sequence = introduce_errors(&mut rng, &sequence, error_rate);
        
        // Generate quality scores (Phred+33)
        let quality = generate_quality(&mut rng, length, error_rate);
        
        // Write FASTQ entry
        writeln!(file, "{}", read_id)?;
        writeln!(file, "{}", sequence)?;
        writeln!(file, "+")?;
        writeln!(file, "{}", quality)?;
    }
    
    // Generate paired-end file if requested
    if paired {
        let paired_output = output.replace(".fastq", "_R2.fastq");
        let mut paired_file = File::create(&paired_output)?;
        
        let mut rng2 = SimpleRng::new(seed.wrapping_add(1));
        
        for i in 0..count {
            let read_id = format!("@read_{}/2", i);
            let sequence = generate_sequence(&mut rng2, length, gc_bias);
            let sequence = introduce_errors(&mut rng2, &sequence, error_rate);
            let quality = generate_quality(&mut rng2, length, error_rate);
            
            writeln!(paired_file, "{}", read_id)?;
            writeln!(paired_file, "{}", sequence)?;
            writeln!(paired_file, "+")?;
            writeln!(paired_file, "{}", quality)?;
        }
    }
    
    Ok(())
}

/// Generate synthetic BAM/SAM data
pub fn generate_bam(
    output: &str,
    count: usize,
    length: usize,
    coverage: f64,
    seed: u32,
) -> Result<(), Box<dyn std::error::Error>> {
    let mut file = File::create(output)?;
    let mut rng = SimpleRng::new(seed);
    
    // Write SAM header
    writeln!(file, "@HD\tVN:1.6\tSO:coordinate")?;
    writeln!(file, "@SQ\tSN:chr1\tLN:1000000")?;
    writeln!(file, "@PG\tID:GenomicStreamEngine\tPN:GenomicStreamEngine\tVN:0.1.0")?;
    
    // Generate alignments
    let reference_len = 1_000_000usize;
    
    for i in 0..count {
        let pos = rng.next_u32() as usize % (reference_len - length) + 1;
        let mapq = 30 + (rng.next_u32() % 30) as u8;
        
        // Simple CIGAR (all matches for simplicity)
        let cigar = format!("{}M", length);
        
        // Generate sequence
        let seq = generate_sequence(&mut rng, length, 0.5);
        let qual = generate_quality(&mut rng, length, 0.001);
        
        // Write SAM record
        writeln!(
            file,
            "read_{}\t0\tchr1\t{}\t{}\t{}\t*\t0\t0\t{}\t{}",
            i, pos, mapq, cigar, seq, qual
        )?;
    }
    
    Ok(())
}

/// Generate synthetic VCF data
pub fn generate_vcf(
    output: &str,
    count: usize,
    titv: f64,
    seed: u32,
) -> Result<(), Box<dyn std::error::Error>> {
    let mut file = File::create(output)?;
    let mut rng = SimpleRng::new(seed);
    
    // Write VCF header
    writeln!(file, "##fileformat=VCFv4.2")?;
    writeln!(file, "##fileDate=20240101")?;
    writeln!(file, "##source=GenomicStreamEngine")?;
    writeln!(file, "##INFO=<ID=DP,Number=1,Type=Integer,Description=\"Total Depth\">")?;
    writeln!(file, "##FORMAT=<ID=GT,Number=1,Type=String,Description=\"Genotype\">")?;
    writeln!(file, "#CHROM\tPOS\tID\tREF\tALT\tQUAL\tFILTER\tINFO\tFORMAT\tSAMPLE1")?;
    
    // Generate variants
    let chromosomes = vec!["chr1", "chr2", "chr3", "chr4", "chr5"];
    
    for _ in 0..count {
        let chrom = chromosomes[rng.next_u32() as usize % chromosomes.len()];
        let pos = rng.next_u32() as usize % 100_000_000 + 1;
        
        // Determine transition vs transversion
        let is_transition = rng.next_f64() < (titv / (1.0 + titv));
        
        let (ref_base, alt_base) = if is_transition {
            generate_transition(&mut rng)
        } else {
            generate_transversion(&mut rng)
        };
        
        let qual = 30.0 + rng.next_f64() * 30.0;
        let dp = 10 + (rng.next_u32() % 90);
        let gt = if rng.next_f64() < 0.3 { "0/1" } else { "0/0" };
        
        writeln!(
            file,
            "{}\t{}\t.\t{}\t{}\t{:.2}\tPASS\tDP={}\tGT\t{}",
            chrom, pos, ref_base, alt_base, qual, dp, gt
        )?;
    }
    
    Ok(())
}

/// Generate reference sequence
pub fn generate_reference(
    output: &str,
    length: usize,
    gc: f64,
    seed: u32,
) -> Result<(), Box<dyn std::error::Error>> {
    let mut file = File::create(output)?;
    let mut rng = SimpleRng::new(seed);
    
    writeln!(file, ">reference_generated len={} gc={:.2}", length, gc)?;
    
    let line_width = 80;
    let sequence = generate_sequence(&mut rng, length, gc);
    
    for chunk in sequence.as_bytes().chunks(line_width) {
        writeln!(file, "{}", std::str::from_utf8(chunk)?)?;
    }
    
    Ok(())
}

// Helper functions
fn generate_sequence(rng: &mut SimpleRng, length: usize, gc_bias: f64) -> String {
    let mut seq = String::with_capacity(length);
    
    for _ in 0..length {
        let is_gc = rng.next_f64() < gc_bias;
        let base = if is_gc {
            if rng.next_bool() { 'G' } else { 'C' }
        } else {
            if rng.next_bool() { 'A' } else { 'T' }
        };
        seq.push(base);
    }
    
    seq
}

fn generate_quality(rng: &mut SimpleRng, length: usize, error_rate: f64) -> String {
    let mut qual = String::with_capacity(length);
    
    for _ in 0..length {
        let q = if rng.next_f64() < error_rate {
            20u8 // Lower quality for errors
        } else {
            35u8 // High quality
        };
        qual.push((q + 33) as char); // Phred+33 encoding
    }
    
    qual
}

fn introduce_errors(rng: &mut SimpleRng, seq: &str, error_rate: f64) -> String {
    let mut result = seq.to_string();
    let bases = ['A', 'C', 'G', 'T'];
    
    for i in 0..result.len() {
        if rng.next_f64() < error_rate {
            let current = result.as_bytes()[i] as char;
            let new_base = bases.iter()
                .filter(|&&b| b != current)
                .nth(rng.next_u32() as usize % 3)
                .unwrap();
            result.replace_range(i..i+1, &new_base.to_string());
        }
    }
    
    result
}

fn generate_transition(rng: &mut SimpleRng) -> (char, char) {
    let pairs = [('A', 'G'), ('G', 'A'), ('C', 'T'), ('T', 'C')];
    pairs[rng.next_u32() as usize % pairs.len()]
}

fn generate_transversion(rng: &mut SimpleRng) -> (char, char) {
    let pairs = [
        ('A', 'C'), ('A', 'T'), ('C', 'A'), ('C', 'G'),
        ('G', 'C'), ('G', 'T'), ('T', 'A'), ('T', 'G'),
    ];
    pairs[rng.next_u32() as usize % pairs.len()]
}

// Simple PRNG (xorshift)
struct SimpleRng {
    state: u64,
}

impl SimpleRng {
    fn new(seed: u32) -> Self {
        Self { state: seed as u64 | 0x1234567890ABCDEF }
    }
    
    fn next_u32(&mut self) -> u32 {
        self.state ^= self.state << 13;
        self.state ^= self.state >> 17;
        self.state ^= self.state << 5;
        (self.state >> 32) as u32
    }
    
    fn next_f64(&mut self) -> f64 {
        (self.next_u32() as f64) / (u32::MAX as f64)
    }
    
    fn next_bool(&mut self) -> bool {
        self.next_u32() & 1 == 1
    }
}
