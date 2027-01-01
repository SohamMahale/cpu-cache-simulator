#include "cache.hpp"
#include <charconv>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>

using namespace std;

uint64_t number(string_view s) {
    int base = 10;
    if (s.substr(0, 2) == "0x" || s.substr(0, 2) == "0X") {
        base = 16;
        s.remove_prefix(2);
    }
    uint64_t value;
    auto end = s.data() + s.size();
    auto result = from_chars(s.data(), end, value, base);
    if (result.ec != errc{} || result.ptr != end)
        throw invalid_argument("Invalid unsigned integer: " + string(s));
    return value;
}

void replay(Cache& cache, const string& path) {
    ifstream file(path);
    if (!file) throw runtime_error("Cannot open " + path);
    size_t row = 0;
    string line;
    while (getline(file, line)) {
        ++row;
        istringstream fields(line.substr(0, line.find('#')));
        string token, extra;
        if (!(fields >> token)) continue;
        try {
            if ((token == "R" || token == "W") && !(fields >> token))
                throw invalid_argument("Missing address");
            if (fields >> extra) throw invalid_argument("Unexpected field: " + extra);
            cache.access(number(token));
        } catch (const invalid_argument& e) {
            throw runtime_error(path + ":" + to_string(row) + ": " + e.what());
        }
    }
    if (file.bad()) throw runtime_error("Read failed: " + path);
    if (!cache.stats().hits && !cache.stats().misses)
        throw runtime_error("Empty trace: " + path);
}

int main(int argc, char** argv) try {
    if (argc < 6) {
        cerr << "Usage: cache BYTES BLOCK_BYTES WAYS lru|fifo|random|all TRACE [TRACE ...]\n";
        return 2;
    }
    auto bytes = number(argv[1]), block = number(argv[2]), ways = number(argv[3]);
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
            replay(cache, argv[i]);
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
