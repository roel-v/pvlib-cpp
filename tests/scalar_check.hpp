#pragma once
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>

namespace {
constexpr double missing = std::numeric_limits<double>::quiet_NaN();
constexpr double infinity = std::numeric_limits<double>::infinity();
struct Result {
    int count = 0, row = -1;
    double worst = -1;
};
std::map<std::string, Result> results;
bool passed = true;

void check(const std::string &name, int id, double value, double expected) {
    auto &r = results[name];
    const bool finite = std::isfinite(expected);
    const double error = finite ? std::abs(value - expected) : 0;
    const bool event = name.rfind("geo_", 0) == 0 || name.rfind("spa_", 0) == 0;
    // Powell path depends on reduction and libm rounding. Upstream allows 1e-5.
    const bool calibrated = name == "convert.n" || name == "convert.L";
    const double limit =
        name.rfind("pvsyst.", 0) == 0   ? 1e-4 * std::abs(expected)
        : name.rfind("desoto.", 0) == 0 ? 1e-5 * std::abs(expected)
        : name == "fit_desoto.R_sh_ref" ? 1e-8 * std::abs(expected)
        : name == "I_o_ref" || name.find(".I_o_ref") != std::string::npos
            ? 1e-20 + 1e-9 * std::abs(expected)
        : name.find(".i0") != std::string::npos ? 1e-22 + 1e-12 * std::abs(expected)
        : name == "adr_roundtrip"               ? 1e-6
        : name.rfind("adr_params.", 0) == 0     ? std::max(3e-8, 1e-3 * std::abs(expected))
        : event                                 ? 2e-6
                : 1e-10 + (calibrated ? 1e-6 : 1e-12) * std::abs(expected);
    const bool matches = finite                 ? error <= limit
                         : std::isnan(expected) ? std::isnan(value)
                                                : value == expected;
    if (r.count++ != id || !matches) {
        passed = false;
        std::cerr.precision(17);
        std::cerr << name << '/' << id << " got " << value << " expected " << expected << '\n';
    }
    if (finite && error > r.worst) {
        r.worst = error;
        r.row = id;
    }
}

int report(int functions, int rows) {
    for (const auto &[name, r] : results) {
        rows -= r.count;
        std::cout << name << " max abs " << r.worst << " at " << r.row << '\n';
    }
    return passed && rows == 0 && static_cast<int>(results.size()) == functions ? 0 : 1;
}
} // namespace
