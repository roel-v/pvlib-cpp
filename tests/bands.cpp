#include <pvlib/spectrum.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::spectrum;
    int offset = 0;
    auto compare = [&](const char *key, const Grid &actual, const Grid &expected) {
        if (actual.size() != 122 || expected.size() != 122)
            throw std::runtime_error("Band count");
        for (int i = 0; i < 122; ++i)
            check(key, offset + i, actual[i], expected[i]);
    };
#include "data/bands/cases.inc"
    return report(8, 2928);
}
