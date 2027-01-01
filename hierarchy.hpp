#pragma once
#include "cache.hpp"

struct Hierarchy {
    Cache l1, l2;
    std::uint64_t memory_reads = 0;

    Hierarchy(std::uint64_t block, std::uint64_t size1, std::uint64_t ways1,
              std::uint64_t size2, std::uint64_t ways2, Policy policy)
        : l1(size1, block, ways1, policy), l2(size2, block, ways2, policy, 43) {}

    void access(std::uint64_t address) {
        if (!l1.access(address) && !l2.access(address)) ++memory_reads;
    }
};
