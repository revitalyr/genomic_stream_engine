module;

import genomic_engine;
import <iostream>;
import <algorithm>;

module :private;

GenomicEngine::GenomicEngine(size_t k) : index(k) {}

GenomicEngine::~GenomicEngine() = default;

void GenomicEngine::load_fastq(const std::string& filename) {
    FastqParser parser(filename);

    Read read;
    size_t id = 0;

    while (parser.next(read)) {
        reads.push_back(std::move(read));
        index.add_read(reads.back(), id);
        ++id;
    }

    std::cout << "Loaded reads: " << reads.size() << "\n";
    std::cout << "Index size: " << index.size() << "\n";
}

const std::vector<Match>* GenomicEngine::query(const std::string& pattern) const {
    return index.find(pattern);
}
