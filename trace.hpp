#pragma once
#include <charconv>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>

namespace trace {
using namespace std;

inline uint64_t number(string_view s) {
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

template<class Consumer>
void replay(Consumer consume, const string& path) {
    ifstream file(path);
    if (!file) throw runtime_error("Cannot open " + path);
    bool seen = false;
    size_t row = 0;
    string line;
    while (getline(file, line)) {
        ++row;
        istringstream fields(line.substr(0, line.find('#')));
        string token, extra;
        if (!(fields >> token)) continue;
        try {
            bool write = token == "W";
            if ((token == "R" || write) && !(fields >> token))
                throw invalid_argument("Missing address");
            if (fields >> extra) throw invalid_argument("Unexpected field: " + extra);
            consume(number(token), write);
            seen = true;
        } catch (const invalid_argument& e) {
            throw runtime_error(path + ":" + to_string(row) + ": " + e.what());
        }
    }
    if (file.bad()) throw runtime_error("Read failed: " + path);
    if (!seen)
        throw runtime_error("Empty trace: " + path);
}

} // namespace trace
