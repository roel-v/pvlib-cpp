#include <pvlib/dates.hpp>
#include "scalar_check.hpp"
#include <vector>
#include <sstream>
#include <fstream>
int main(int argc, char **argv) {
    using namespace pvlib::tools;
    TimeZone utc, west("Etc/GMT+5", -18000);
    std::istringstream transitions(
        "Europe/Amsterdam 1704067200 1735689600 3600\n1711846800 7200\n1729990800 3600\n");
    auto ams = TimeZone::read(transitions);
    Index a{1, 2}, b{4, 5};
    if (get_pandas_index({nullptr, &a, &b}) != &a || get_pandas_index({nullptr}))
        return 1;
    if (argc == 2) {
        std::ifstream f(argv[1]);
        ams = TimeZone::read(f);
    }

    auto compare = [](const char *key, const auto &actual, const std::vector<double> &expected) {
        if (actual.size() != expected.size())
            throw std::runtime_error("Series length");
        int offset = results[key].count;
        for (size_t i = 0; i < actual.size(); ++i)
            check(key, offset + int(i), actual[i], expected[i]);
    };

#include "data/dates/cases.inc"
    return report(10, 136);
}
