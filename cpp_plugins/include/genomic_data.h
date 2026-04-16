#pragma once

#include <string>
#include <cstddef>

struct Read {
    std::string id;
    std::string sequence;
    std::string quality;
};

struct Match {
    size_t read_id;
    size_t position;
};
