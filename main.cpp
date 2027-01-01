#include "cache.hpp"
#include "trace.hpp"

using namespace std;

int main(int argc, char** argv) try {
    if (argc < 6) {
        cerr << "Usage: cache BYTES BLOCK_BYTES WAYS lru|fifo|random|all TRACE [TRACE ...]\n";
        return 2;
    }
    auto bytes = trace::number(argv[1]), block = trace::number(argv[2]), ways = trace::number(argv[3]);
    string choice = argv[4];
    if (choice != "all" && choice != "lru" && choice != "fifo" && choice != "random")
        throw invalid_argument("Unknown policy: " + choice);
    cout << "trace,bytes,block,ways,policy,accesses,hits,misses,evictions,hit_pct,miss_pct\n";
    for (int i = 5; i < argc; ++i) {
        for (string name : {"lru", "fifo", "random"}) {
            if (choice != "all" && choice != name) continue;
            auto policy = name == "lru" ? Policy::LRU :
                          name == "fifo" ? Policy::FIFO : Policy::Random;
            Cache cache(bytes, block, ways, policy);
            trace::replay([&](uint64_t addr, bool) { cache.access(addr); }, argv[i]);
            auto s = cache.stats();
            auto total = s.hits + s.misses;
            cout << quoted(argv[i], '"', '"') << ',' << bytes << ',' << block << ','
                 << ways << ',' << name << ',' << total << ',' << s.hits << ','
                 << s.misses << ',' << s.evictions << ',' << fixed << setprecision(2)
                 << 100.0 * s.hits / total << ',' << 100.0 * s.misses / total << '\n';
        }
    }
} catch (const exception& e) {
    cerr << e.what() << '\n';
    return 1;
}
