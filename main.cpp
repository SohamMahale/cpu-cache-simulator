#include "hierarchy.hpp"
#include "trace.hpp"

using namespace std;

int hierarchy(int argc, char** argv) {
    if (argc < 13)
        throw invalid_argument("Usage: cache hierarchy BLOCK L1_BYTES L1_WAYS L2_BYTES L2_WAYS "
                               "lru|fifo|random wb|wt|both L1_CYC L2_CYC MEM_CYC TRACE ...");
    using trace::number;
    string replacement = argv[7], writes = argv[8];
    Policy policy;
    if (replacement == "lru") policy = Policy::LRU;
    else if (replacement == "fifo") policy = Policy::FIFO;
    else if (replacement == "random") policy = Policy::Random;
    else throw invalid_argument("Expected lru, fifo or random");
    if (writes != "wb" && writes != "wt" && writes != "both")
        throw invalid_argument("Expected wb, wt or both");
    auto c1 = number(argv[9]), c2 = number(argv[10]), mem = number(argv[11]);
    if (!c1 || !c2 || !mem) throw invalid_argument("Cycle costs must be positive");
    cout << "trace,block,l1_bytes,l1_ways,l2_bytes,l2_ways,policy,write,l1_cycles,l2_cycles,"
            "mem_cycles,l1_hits,l1_misses,l1_evictions,l1_writebacks,l2_hits,l2_misses,"
            "l2_evictions,mem_reads,mem_writes,amat_cycles\n";
    for (int i = 12; i < argc; ++i) {
        for (string mode : {"wb", "wt"}) {
            if (writes != "both" && mode != writes) continue;
            Hierarchy h(number(argv[2]), number(argv[3]), number(argv[4]), number(argv[5]),
                        number(argv[6]), policy, mode == "wb" ? Write::Back : Write::Through);
            trace::replay([&](uint64_t addr, bool write) { h.access(addr, write); }, argv[i]);
            auto a = h.l1.stats(), b = h.l2.stats();
            cout << quoted(argv[i], '"', '"');
            for (int j = 2; j <= 6; ++j) cout << ',' << number(argv[j]);
            cout << ',' << replacement << ',' << mode << ',' << c1 << ',' << c2 << ',' << mem
                 << ',' << a.hits << ',' << a.misses << ',' << a.evictions << ',' << h.l1_writebacks
                 << ',' << b.hits << ',' << b.misses << ',' << b.evictions << ',' << h.memory_reads
                 << ',' << h.memory_writes << ',' << fixed << setprecision(3) << h.amat(c1, c2, mem) << '\n';
        }
    }
    return 0;
}

int main(int argc, char** argv) try {
    if (argc > 1 && string_view(argv[1]) == "hierarchy") return hierarchy(argc, argv);
    if (argc < 6) {
        cerr << "Usage: cache BYTES BLOCK_BYTES WAYS lru|fifo|random|all TRACE [TRACE ...]\n"
                "Run cache hierarchy for two-level usage.\n";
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
