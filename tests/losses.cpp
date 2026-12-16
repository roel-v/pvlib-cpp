#include <pvlib/losses.hpp>
#include "scalar_check.hpp"
#include <vector>
int main() {
    using namespace pvlib::snow;
    using namespace pvlib::soiling;
    auto compare = [](const char *key, const auto &actual, const std::vector<double> &expected) {
        if (actual.size() != expected.size())
            throw std::runtime_error("Series length");
        int offset = results[key].count;
        for (size_t i = 0; i < actual.size(); ++i)
            check(key, offset + int(i), actual[i], expected[i]);
    };

#include "data/losses/cases.inc"
    return report(6, 280);
}
