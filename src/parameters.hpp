#pragma once
#include <pvlib/pvsystem.hpp>
#include <algorithm>
#include <initializer_list>
#include <stdexcept>
namespace pvlib::pvsystem::params {
inline std::optional<double> find(const Module &m, const std::string &k) {
    auto it = m.find(k);
    if (it != m.end())
        return it->second;
    return {};
}
inline double get(const Module &m, const std::string &key, double fallback) {
    return find(m, key).value_or(fallback);
}
inline bool has(const Module &m, std::initializer_list<const char *> keys) {
    return std::all_of(keys.begin(), keys.end(), [&](auto k) { return m.count(k) != 0; });
}
inline std::string lower(std::string s) {
    for (char &c : s)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return s;
}
} // namespace pvlib::pvsystem::params
