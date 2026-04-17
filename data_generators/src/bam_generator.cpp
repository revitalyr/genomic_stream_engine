#include "bam_generator.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

namespace genomic {

BamGenerator::BamGenerator(const BamGeneratorConfig& config)
    : config_(config)
    , rng_(config.seed)
    , pos_dist_(1, static_cast<uint32_t>(config.reference_length))
    , insert_dist_(static_cast<double>(config.insert_size), static_cast<double>(config.insert_size_std))
{
    // Generate default reference if not set
    if (reference_.empty()) {
        reference_.reserve(config.reference_length);
        std::uniform_int_distribution<int> base(0, 3);
        const char bases[] = {'A', 'C', 'G', 'T'};
        for (size_t i = 0; i < std::min(config.reference_length, static_cast<size_t>(1000000)); ++i) {
            reference_.push_back(bases[base(rng_)]);
        }
    }
}

char BamGenerator::randomBase() {
    std::uniform_int_distribution<int> base(0, 3);
    const char bases[] = {'A', 'C', 'G', 'T'};
    return bases[base(rng_)];
}

char BamGenerator::mutate(char base) {
    std::uniform_int_distribution<int> base_dist(0, 3);
    const char bases[] = {'A', 'C', 'G', 'T'};
    char new_base = bases[base_dist(rng_)];
    while (new_base == base) {
        new_base = bases[base_dist(rng_)];
    }
    return new_base;
}

std::string BamGenerator::extractSequence(uint32_t pos, size_t len) {
    std::string seq;
    seq.reserve(len);
    
    uint32_t start = pos - 1;  // 0-based
    for (size_t i = 0; i < len; ++i) {
        size_t ref_idx = (start + i) % reference_.length();
        seq.push_back(reference_[ref_idx]);
    }
    
    return seq;
}

std::string BamGenerator::generateReadFromRef(uint32_t pos, size_t len) {
    return extractSequence(pos, len);
}

std::vector<BamGenerator::CigarOp> BamGenerator::generateCigar(size_t read_len, bool has_errors) {
    std::vector<CigarOp> ops;
    
    if (!has_errors) {
        ops.push_back({'M', static_cast<uint32_t>(read_len)});
        return ops;
    }
    
    // Generate CIGAR with mismatches and indels
    size_t pos = 0;
    while (pos < read_len) {
        std::uniform_int_distribution<size_t> len_dist(1, std::min(static_cast<size_t>(10), read_len - pos));
        std::uniform_real_distribution<double> op_dist(0.0, 1.0);
        
        double r = op_dist(rng_);
        size_t len = len_dist(rng_);
        
        if (r < 0.9) {
            // Match
            ops.push_back({'M', static_cast<uint32_t>(len)});
        } else if (r < 0.95) {
            // Deletion
            ops.push_back({'D', static_cast<uint32_t>(len)});
        } else {
            // Insertion
            ops.push_back({'I', static_cast<uint32_t>(len)});
        }
        
        pos += len;
    }
    
    return ops;
}

std::string BamGenerator::cigarToString(const std::vector<CigarOp>& ops) {
    std::stringstream ss;
    for (const auto& op : ops) {
        ss << op.len << op.op;
    }
    return ss.str();
}

void BamGenerator::introduceErrors(std::string& seq, std::string& qual) {
    for (size_t i = 0; i < seq.length(); ++i) {
        if (prob_dist_(rng_) < config_.error_rate) {
            seq[i] = mutate(seq[i]);
            qual[i] = static_cast<char>(20 + 33);  // Lower quality
        }
    }
}

std::string BamGenerator::generateQuality(size_t len, bool has_errors) {
    std::string qual;
    qual.reserve(len);
    
    std::normal_distribution<double> q_dist(config_.base_quality, 5.0);
    
    for (size_t i = 0; i < len; ++i) {
        int q = static_cast<int>(q_dist(rng_));
        if (has_errors && prob_dist_(rng_) < 0.1) {
            q = std::max(10, q / 2);
        }
        q = std::clamp(q, 0, 41);
        qual.push_back(static_cast<char>(q + 33));
    }
    
    return qual;
}

Alignment BamGenerator::generateAlignment(size_t index) {
    Alignment aln;
    
    // Determine if unmapped
    bool is_unmapped = (prob_dist_(rng_) < config_.unmapped_rate);
    bool is_duplicate = (prob_dist_(rng_) < config_.duplicate_rate);
    bool is_qcfail = (prob_dist_(rng_) < 0.001);
    
    aln.qname = "read_" + std::to_string(index);
    aln.flag = 0;
    aln.rname = config_.reference_name;
    aln.mapq = is_unmapped ? 0 : static_cast<uint8_t>(30 + prob_dist_(rng_) * 30);
    aln.rnext = "*";
    aln.pnext = 0;
    aln.tlen = 0;
    aln.tags = "";
    
    if (is_unmapped) {
        aln.flag = aln.flag | SamFlag::Unmapped;
        aln.pos = 0;
        aln.cigar = "*";
        aln.seq = std::string(config_.read_length, 'N');
        aln.qual = std::string(config_.read_length, '#');
        ++stats_.unmapped_reads;
    } else {
        aln.pos = pos_dist_(rng_);
        bool has_errors = (prob_dist_(rng_) < config_.error_rate);
        
        aln.seq = generateReadFromRef(aln.pos, config_.read_length);
        introduceErrors(aln.seq, aln.qual);
        aln.qual = generateQuality(config_.read_length, has_errors);
        
        auto cigar_ops = generateCigar(config_.read_length, has_errors);
        aln.cigar = cigarToString(cigar_ops);
        
        ++stats_.mapped_reads;
    }
    
    if (is_duplicate) {
        aln.flag = aln.flag | SamFlag::Duplicate;
        ++stats_.duplicate_reads;
    }
    if (is_qcfail) {
        aln.flag = aln.flag | SamFlag::QCFail;
    }
    
    ++stats_.total_reads;
    
    return aln;
}

std::pair<Alignment, Alignment> BamGenerator::generatePairedAlignment(size_t index) {
    Alignment aln1, aln2;
    
    bool is_unmapped = (prob_dist_(rng_) < config_.unmapped_rate);
    bool is_duplicate = (prob_dist_(rng_) < config_.duplicate_rate);
    
    // Generate insert size
    int insert = static_cast<int>(insert_dist_(rng_));
    insert = std::max(static_cast<int>(config_.read_length * 2), insert);
    
    // Position for read 1
    uint32_t pos1 = pos_dist_(rng_);
    uint32_t pos2 = pos1 + insert - static_cast<uint32_t>(config_.read_length);
    
    if (pos2 > config_.reference_length) {
        pos2 = config_.reference_length - static_cast<uint32_t>(config_.read_length);
    }
    
    // Read 1
    aln1.qname = "read_" + std::to_string(index);
    aln1.flag = SamFlag::Paired | SamFlag::Read1;
    aln1.rname = config_.reference_name;
    aln1.pos = pos1;
    aln1.mapq = is_unmapped ? 0 : static_cast<uint8_t>(30 + prob_dist_(rng_) * 30);
    aln1.rnext = "=";
    aln1.pnext = pos2;
    
    // Read 2
    aln2.qname = aln1.qname;
    aln2.flag = SamFlag::Paired | SamFlag::Read2;
    aln2.rname = config_.reference_name;
    aln2.pos = pos2;
    aln2.mapq = is_unmapped ? 0 : static_cast<uint8_t>(30 + prob_dist_(rng_) * 30);
    aln2.rnext = "=";
    aln2.pnext = pos1;
    
    if (is_unmapped) {
        aln1.flag = aln1.flag | SamFlag::Unmapped | SamFlag::MateUnmapped;
        aln2.flag = aln2.flag | SamFlag::Unmapped | SamFlag::MateUnmapped;
        aln1.pos = 0;
        aln2.pos = 0;
        aln1.cigar = "*";
        aln2.cigar = "*";
        aln1.seq = std::string(config_.read_length, 'N');
        aln2.seq = std::string(config_.read_length, 'N');
        aln1.qual = std::string(config_.read_length, '#');
        aln2.qual = std::string(config_.read_length, '#');
        aln1.tlen = 0;
        aln2.tlen = 0;
        ++stats_.unmapped_reads;
        ++stats_.unmapped_reads;
    } else {
        aln1.flag = aln1.flag | SamFlag::ProperPair;
        aln2.flag = aln2.flag | SamFlag::ProperPair | SamFlag::Reverse;
        
        bool has_errors = (prob_dist_(rng_) < config_.error_rate);
        
        aln1.seq = generateReadFromRef(pos1, config_.read_length);
        introduceErrors(aln1.seq, aln1.qual);
        aln1.qual = generateQuality(config_.read_length, has_errors);
        
        // Read 2 is reverse complement
        aln2.seq = generateReadFromRef(pos2, config_.read_length);
        std::reverse(aln2.seq.begin(), aln2.seq.end());
        for (char& c : aln2.seq) {
            switch (c) {
                case 'A': c = 'T'; break;
                case 'T': c = 'A'; break;
                case 'C': c = 'G'; break;
                case 'G': c = 'C'; break;
            }
        }
        introduceErrors(aln2.seq, aln2.qual);
        aln2.qual = generateQuality(config_.read_length, has_errors);
        std::reverse(aln2.qual.begin(), aln2.qual.end());
        
        auto cigar_ops = generateCigar(config_.read_length, has_errors);
        aln1.cigar = cigarToString(cigar_ops);
        aln2.cigar = aln1.cigar;
        
        aln1.tlen = static_cast<int32_t>(insert);
        aln2.tlen = -static_cast<int32_t>(insert);
        
        ++stats_.mapped_reads;
        ++stats_.mapped_reads;
        ++stats_.properly_paired;
    }
    
    if (is_duplicate) {
        aln1.flag = aln1.flag | SamFlag::Duplicate;
        aln2.flag = aln2.flag | SamFlag::Duplicate;
        ++stats_.duplicate_reads;
        ++stats_.duplicate_reads;
    }
    
    ++stats_.total_reads;
    ++stats_.total_reads;
    ++stats_.paired_reads;
    ++stats_.paired_reads;
    
    return {aln1, aln2};
}

std::vector<Alignment> BamGenerator::generateAlignments() {
    std::vector<Alignment> alignments;
    alignments.reserve(config_.num_reads);
    
    if (config_.paired_end) {
        size_t num_pairs = config_.num_reads / 2;
        for (size_t i = 0; i < num_pairs; ++i) {
            auto [aln1, aln2] = generatePairedAlignment(i);
            alignments.push_back(std::move(aln1));
            alignments.push_back(std::move(aln2));
        }
    } else {
        for (size_t i = 0; i < config_.num_reads; ++i) {
            alignments.push_back(generateAlignment(i));
        }
    }
    
    return alignments;
}

bool BamGenerator::writeToSam(const fs::path& filepath) {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    
    writeSamHeader(file, config_.reference_name, config_.reference_length);
    
    auto alignments = generateAlignments();
    for (const auto& aln : alignments) {
        writeAlignment(file, aln);
    }
    
    // Calculate mean coverage
    stats_.mean_coverage = static_cast<double>(stats_.mapped_reads * config_.read_length) / config_.reference_length;
    
    return true;
}

bool BamGenerator::writeToBam(const fs::path& filepath) {
    // For now, write SAM - real BAM requires htslib
    return writeToSam(filepath.string() + ".sam");
}

void BamGenerator::setReference(const std::string& sequence) {
    reference_ = sequence;
}

void writeSamHeader(std::ostream& out, const std::string& ref_name, size_t ref_len) {
    out << "@HD\tVN:1.6\tSO:coordinate\n";
    out << "@SQ\tSN:" << ref_name << "\tLN:" << ref_len << "\n";
    out << "@PG\tID:GenomicStreamEngine\tPN:GenomicStreamEngine\tVN:0.1.0\n";
}

void writeAlignment(std::ostream& out, const Alignment& aln) {
    out << aln.qname << "\t"
        << aln.flag << "\t"
        << aln.rname << "\t"
        << aln.pos << "\t"
        << static_cast<int>(aln.mapq) << "\t"
        << aln.cigar << "\t"
        << aln.rnext << "\t"
        << aln.pnext << "\t"
        << aln.tlen << "\t"
        << aln.seq << "\t"
        << aln.qual;
    
    if (!aln.tags.empty()) {
        out << "\t" << aln.tags;
    }
    
    out << "\n";
}

std::string flagToString(uint16_t flag) {
    std::vector<std::string> flags;
    if (flag & 0x1) flags.push_back("PAIRED");
    if (flag & 0x2) flags.push_back("PROPER_PAIR");
    if (flag & 0x4) flags.push_back("UNMAP");
    if (flag & 0x8) flags.push_back("MUNMAP");
    if (flag & 0x10) flags.push_back("REVERSE");
    if (flag & 0x20) flags.push_back("MREVERSE");
    if (flag & 0x40) flags.push_back("READ1");
    if (flag & 0x80) flags.push_back("READ2");
    if (flag & 0x100) flags.push_back("SECONDARY");
    if (flag & 0x200) flags.push_back("QCFAIL");
    if (flag & 0x400) flags.push_back("DUP");
    if (flag & 0x800) flags.push_back("SUPPLEMENTARY");
    
    std::string result;
    for (size_t i = 0; i < flags.size(); ++i) {
        if (i > 0) result += ",";
        result += flags[i];
    }
    return result;
}

} // namespace genomic
