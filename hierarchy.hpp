#pragma once
#include "cache.hpp"

enum class Write { Back, Through };

struct Hierarchy {
    Cache l1, l2;
    Write mode;
    std::uint64_t memory_reads = 0, memory_writes = 0, l1_writebacks = 0;

    double amat(double l1_cycles, double l2_cycles, double memory_cycles) const {
        auto first = l1.stats(), second = l2.stats();
        auto requests = first.hits + first.misses;
        if (!requests) throw std::logic_error("AMAT requires at least one access");
        return l1_cycles + (l2_cycles * (second.hits + second.misses)
               + memory_cycles * (memory_reads + memory_writes)) / requests;
    }

    Hierarchy(std::uint64_t block, std::uint64_t size1, std::uint64_t ways1,
              std::uint64_t size2, std::uint64_t ways2, Policy policy,
              Write mode = Write::Back)
        : l1(size1, block, ways1, policy), l2(size2, block, ways2, policy, 43),
          mode(mode) {}

    void access(std::uint64_t address, bool write = false) {
        auto result = l1.lookup(address, write && mode == Write::Back);
        if (result.writeback) {
            ++l1_writebacks;
            // A complete dirty line needs no memory read on an L2 miss.
            if (l2.lookup(*result.writeback, true).writeback) ++memory_writes;
        }
        if (!result.hit || (write && mode == Write::Through)) {
            auto lower = l2.lookup(address, false);
            if (lower.writeback) ++memory_writes;
            if (!lower.hit) ++memory_reads;
            if (write && mode == Write::Through) ++memory_writes;
        }
    }
};
