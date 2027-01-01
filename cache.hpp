#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <random>
#include <optional>

enum class Policy { LRU, FIFO, Random };

struct Stats {
    std::uint64_t hits = 0, misses = 0, evictions = 0;
};

class Cache {
    struct Line {
        bool valid = false;
        std::uint64_t tag = 0;
        std::uint64_t stamp = 0;
        bool dirty = false;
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

    struct Result {
        bool hit;
        std::optional<std::uint64_t> writeback;
    };

    bool access(std::uint64_t address) { return lookup(address, false).hit; }

    Result lookup(std::uint64_t address, bool mark_dirty) {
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
                line->dirty |= mark_dirty;
                return {true, std::nullopt};
            }
            if (line->stamp < victim->stamp) victim = line;
        }
        ++counts.misses;
        if (victim->valid) {
            ++counts.evictions;
            if (policy == Policy::Random)
                victim = first + std::uniform_int_distribution<std::uint64_t>(0, ways - 1)(rng);
        }
        Result result{false, std::nullopt};
        if (victim->dirty)
            result.writeback = (victim->tag * sets + block % sets) * block_size;
        *victim = {true, tag, now, mark_dirty};
        return result;
    }

    Stats stats() const { return counts; }
};
