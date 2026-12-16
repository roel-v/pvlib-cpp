#include <pvlib/scaling.hpp>
#include "scalar_check.hpp"
#include <vector>
int main() {
    using namespace pvlib::scaling;
    auto compare = [](const char *key, const auto &actual, const std::vector<double> &expected) {
        if (actual.size() != expected.size())
            throw std::runtime_error("Series length");
        int offset = results[key].count;
        for (size_t i = 0; i < actual.size(); ++i)
            check(key, offset + int(i), actual[i], expected[i]);
    };
    auto sample = [](const Series &x) {
        Series out;
        for (int i : {0, 1, 4096, 5001, 5002, 5003, 5004, 9999})
            out.push_back(x.at(i));
        return out;
    };
#include "data/scaling/cases.inc"
    return report(4, 492);
}
