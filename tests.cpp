#include "cache.hpp"
#include <cassert>

int main() {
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
