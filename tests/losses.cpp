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
    auto washed = [](const Series &washes) {
        return kimber({0, 86400, 172800, 259200}, {0, 0, 0, 0}, 6, .01, 0, .3, washes, .1);
    };
    if (washed({172800, 0, 172800}) != washed({0, 172800}) || washed({172800})[2] != 0)
        return 2;
    for (double bad : {1., NAN * 1.}) {
        try {
            washed({bad});
            return 3;
        } catch (const std::invalid_argument &) {
        }
    }
    return report(6, 280);
}
