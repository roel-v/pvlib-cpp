#include <pvlib/clearsky.hpp>
#include "scalar_check.hpp"
#include <cmath>
int main() {
    using namespace pvlib::clearsky;
    int iteration = 0;
    auto compare = [](std::string name, const auto &actual, std::vector<double> expected) {
        if (actual.size() != expected.size())
            throw std::runtime_error(name);
        int start = results[name].count;
        for (size_t j = 0; j < expected.size(); ++j)
            check(name, start + int(j), actual[j], expected[j]);
    };
#include "data/detection/cases.inc"
    try {
        detect_clearsky({1, 2}, {1, 2}, 1);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    // Squaring these increments overflows even though their lengths are representable.
    const auto large = detect_clearsky({0, 1e200, 2e200}, {1, 1, 1}, 1, false, Thresholds{3});
    if (!std::isfinite(large.line_length.at(1)) || large.line_length.at(1) < 1e200)
        return 3;
    return report(14, 1565);
}
