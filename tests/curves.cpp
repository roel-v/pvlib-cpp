#include <pvlib/ivtools.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::ivtools;
#include "data/curves/cases.inc"
    try {
        fit_sandia_simple({0, 1, 2}, {1, 1, 1});
        return 2;
    } catch (const std::runtime_error &) {
    }
    return report(14, 69);
}
