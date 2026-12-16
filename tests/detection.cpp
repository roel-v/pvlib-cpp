#include <pvlib/clearsky.hpp>
#include "scalar_check.hpp"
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
    return report(14, 1565);
}
