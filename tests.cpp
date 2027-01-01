#include "hierarchy.hpp"
#include <cassert>

int main() {
    Hierarchy back(4, 4, 1, 8, 1, Policy::LRU);
    Hierarchy through(4, 4, 1, 8, 1, Policy::LRU, Write::Through);
    for (auto* h : {&back, &through}) {
        h->access(0, true);
        h->access(1, true);
        h->access(4);
        assert(h->memory_reads == 2);
    }
    assert(back.l1_writebacks == 1 && back.memory_writes == 0);
    assert(through.l1_writebacks == 0 && through.memory_writes == 2);
    assert(back.amat(1, 10, 90) == 71);
    assert(through.amat(1, 10, 90) == 131);
    back.access(8);
    assert(back.memory_writes == 1 && back.memory_reads == 3);
    Cache dirty(16, 4);
    dirty.lookup(7, true);
    assert(dirty.lookup(20, false).writeback == 4);
    Hierarchy levels(4, 4, 1, 8, 2, Policy::LRU);
    for (auto address : {0, 3, 4, 0}) levels.access(address);
    assert(levels.l1.stats().hits == 1 && levels.l1.stats().misses == 3);
    assert(levels.l2.stats().hits == 1 && levels.memory_reads == 2);
    assert(levels.amat(1, 10, 100) == 58.5);
    for (auto policy : {Policy::LRU, Policy::FIFO, Policy::Random}) {
        Cache cache(16, 4, 2, policy);
        for (auto address : {0, 8, 4, 12}) assert(!cache.access(address));
        assert(cache.access(0));
        assert(!cache.access(16));
        assert(cache.access(4) && cache.access(12));
        assert(cache.stats().evictions == 1);
        bool kept = cache.access(0);
        if (policy == Policy::LRU) assert(kept);
        if (policy == Policy::FIFO) assert(!kept);
    }
    Cache a(8, 4, 2, Policy::Random), b(8, 4, 2, Policy::Random);
    for (int i = 0; i < 500; ++i)
        assert(a.access(i % 12) == b.access(i % 12));
    for (auto ways : {0, 3, 8}) {
        try {
            Cache invalid(16, 4, ways);
            assert(false);
        } catch (const std::invalid_argument&) {}
    }
    Cache direct(16, 4);
    assert(!direct.access(0));
    assert(direct.access(3));
    assert(!direct.access(4));
    assert(!direct.access(16));
    assert(!direct.access(0));
    assert(direct.stats().hits == 1);
    assert(direct.stats().misses == 4);
    assert(direct.stats().evictions == 2);
    for (auto block : {0, 3, 32}) {
        try {
            Cache invalid(16, block);
            assert(false);
        } catch (const std::invalid_argument&) {}
    }
}
