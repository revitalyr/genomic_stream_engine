export module genomic_data;

import <string>;
import <cstddef>;

export struct Read {
    std::string id;
    std::string sequence;
    std::string quality;
};

export struct Match {
    size_t read_id;
    size_t position;
};
