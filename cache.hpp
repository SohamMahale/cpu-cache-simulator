#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <random>

enum class Policy { LRU, FIFO, Random };

struct Stats {
    std::uint64_t hits = 0, misses = 0, evictions = 0;
};

class Cache {
    struct Line {
        bool valid = false;
        std::uint64_t tag = 0;
        std::uint64_t stamp = 0;
    };
    std::uint64_t block_size;
    std::vector<Line> lines;
    Stats counts;
    std::uint64_t ways;
    Policy policy;
    std::mt19937 rng;

public:
    Cache(std::uint64_t capacity, std::uint64_t block, std::uint64_t ways = 1,
          Policy policy = Policy::LRU, unsigned seed = 42)
        : block_size(block), ways(ways), policy(policy), rng(seed) {
        if (!block || !capacity || capacity % block)
            throw std::invalid_argument("Capacity must contain a positive whole number of blocks");
        if (!ways || (capacity / block) % ways || capacity / block > lines.max_size())
            throw std::invalid_argument("Ways must divide the line count and fit in memory");
        lines.resize(capacity / block);
    }

    bool access(std::uint64_t address) {
        const auto block = address / block_size;
        const auto sets = lines.size() / ways;
        auto* first = lines.data() + (block % sets) * ways;
        const auto tag = block / sets;
        const auto now = counts.hits + counts.misses + 1;
        auto* victim = first;
        for (auto* line = first; line != first + ways; ++line) {
            // Fills are contiguous because lines are never invalidated.
            if (!line->valid) {
                victim = line;
                break;
            }
            if (line->tag == tag) {
                ++counts.hits;
                if (policy == Policy::LRU) line->stamp = now;
                return true;
            }
            if (line->stamp < victim->stamp) victim = line;
        }
        ++counts.misses;
        if (victim->valid) {
            ++counts.evictions;
            if (policy == Policy::Random)
                victim = first + std::uniform_int_distribution<std::uint64_t>(0, ways - 1)(rng);
        }
        *victim = {true, tag, now};
        return false;
    }

    Stats stats() const { return counts; }
};
