#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>

struct Stats {
    std::uint64_t hits = 0, misses = 0, evictions = 0;
};

class Cache {
    struct Line {
        bool valid = false;
        std::uint64_t tag = 0;
    };
    std::uint64_t block_size;
    std::vector<Line> lines;
    Stats counts;

public:
    Cache(std::uint64_t capacity, std::uint64_t block) : block_size(block) {
        if (!block || !capacity || capacity % block)
            throw std::invalid_argument("Capacity must contain a positive whole number of blocks");
        lines.resize(capacity / block);
    }

    bool access(std::uint64_t address) {
        const auto block = address / block_size;
        auto& line = lines[block % lines.size()];
        const auto tag = block / lines.size();
        if (line.valid && line.tag == tag) {
            ++counts.hits;
            return true;
        }
        ++counts.misses;
        if (line.valid) ++counts.evictions;
        line = {true, tag};
        return false;
    }

    Stats stats() const { return counts; }
};
