#include <iostream>
#include <string>
#include <filesystem>
#include "fastq_generator.h"
#include "bam_generator.h"
#include "vcf_generator.h"

namespace fs = std::filesystem;
using namespace genomic;

void printUsage(const char* program) {
    std::cout << "Usage: " << program << " <command> [options]\n\n";
    std::cout << "Commands:\n";
    std::cout << "  generate-fastq    Generate synthetic FASTQ file\n";
    std::cout << "  generate-bam       Generate synthetic SAM/BAM file\n";
    std::cout << "  generate-vcf       Generate synthetic VCF file\n";
    std::cout << "\nOptions:\n";
    std::cout << "  -o, --output <path>    Output file path\n";
    std::cout << "  -n, --num <count>      Number of reads/variants (default: 1000)\n";
    std::cout << "  -l, --length <len>     Read length (default: 150)\n";
    std::cout << "  --paired               Generate paired-end reads\n";
    std::cout << "  -s, --seed <seed>      Random seed (default: 42)\n";
    std::cout << "  -h, --help             Show this help\n";
}

int generateFastq(int argc, char* argv[]) {
    std::string output = "output.fastq";
    size_t num_reads = 1000;
    size_t min_len = 50;
    size_t max_len = 150;
    bool paired = false;
    uint32_t seed = 42;
    
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            output = argv[++i];
        } else if ((arg == "-n" || arg == "--num") && i + 1 < argc) {
            num_reads = std::stoull(argv[++i]);
        } else if ((arg == "-l" || arg == "--length") && i + 1 < argc) {
            max_len = std::stoull(argv[++i]);
            min_len = max_len / 2;
        } else if (arg == "--paired") {
            paired = true;
        } else if ((arg == "-s" || arg == "--seed") && i + 1 < argc) {
            seed = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    FastqGeneratorConfig config;
    config.num_reads = num_reads;
    config.min_length = min_len;
    config.max_length = max_len;
    config.seed = seed;
    config.paired_end = paired;
    
    FastqGenerator gen(config);
    
    bool success;
    if (paired) {
        success = gen.writePairedFiles(output + "_R1.fastq", output + "_R2.fastq", num_reads / 2);
    } else {
        success = gen.writeToFile(output, num_reads);
    }
    
    if (success) {
        std::cout << "Generated " << num_reads << " reads to " << output << std::endl;
        std::cout << "Total bases: " << gen.getTotalBasesGenerated() << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to generate FASTQ file" << std::endl;
        return 1;
    }
}

int generateBam(int argc, char* argv[]) {
    std::string output = "output.sam";
    size_t num_reads = 10000;
    size_t read_len = 150;
    bool paired = true;
    uint32_t seed = 42;
    
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            output = argv[++i];
        } else if ((arg == "-n" || arg == "--num") && i + 1 < argc) {
            num_reads = std::stoull(argv[++i]);
        } else if ((arg == "-l" || arg == "--length") && i + 1 < argc) {
            read_len = std::stoull(argv[++i]);
        } else if (arg == "--single") {
            paired = false;
        } else if ((arg == "-s" || arg == "--seed") && i + 1 < argc) {
            seed = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    BamGeneratorConfig config;
    config.num_reads = num_reads;
    config.read_length = read_len;
    config.paired_end = paired;
    config.seed = seed;
    
    BamGenerator gen(config);
    
    bool success = gen.writeToSam(output);
    
    if (success) {
        auto stats = gen.getStats();
        std::cout << "Generated " << stats.total_reads << " alignments to " << output << std::endl;
        std::cout << "Mapped: " << stats.mapped_reads << ", Unmapped: " << stats.unmapped_reads << std::endl;
        std::cout << "Mean coverage: " << stats.mean_coverage << "x" << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to generate SAM file" << std::endl;
        return 1;
    }
}

int generateVcf(int argc, char* argv[]) {
    std::string output = "output.vcf";
    size_t num_variants = 10000;
    uint32_t seed = 42;
    
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            output = argv[++i];
        } else if ((arg == "-n" || arg == "--num") && i + 1 < argc) {
            num_variants = std::stoull(argv[++i]);
        } else if ((arg == "-s" || arg == "--seed") && i + 1 < argc) {
            seed = static_cast<uint32_t>(std::stoul(argv[++i]));
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    VcfGeneratorConfig config;
    config.num_variants = num_variants;
    config.seed = seed;
    
    VcfGenerator gen(config);
    
    bool success = gen.writeToFile(output);
    
    if (success) {
        auto stats = gen.getStats();
        std::cout << "Generated " << num_variants << " variants to " << output << std::endl;
        std::cout << "SNPs: " << stats.snps << ", Insertions: " << stats.insertions << ", Deletions: " << stats.deletions << std::endl;
        std::cout << "Ti/Tv ratio: " << static_cast<double>(stats.transitions) / stats.transversions << std::endl;
        return 0;
    } else {
        std::cerr << "Failed to generate VCF file" << std::endl;
        return 1;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string command = argv[1];
    
    if (command == "generate-fastq") {
        return generateFastq(argc, argv);
    } else if (command == "generate-bam") {
        return generateBam(argc, argv);
    } else if (command == "generate-vcf") {
        return generateVcf(argc, argv);
    } else if (command == "-h" || command == "--help") {
        printUsage(argv[0]);
        return 0;
    } else {
        std::cerr << "Unknown command: " << command << std::endl;
        printUsage(argv[0]);
        return 1;
    }
}
