#include <pvlib/inverter.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::inverter;
    using pvlib::transformer::simple_efficiency;
#include "data/ac/cases.inc"
    try {
        sandia_multi({25, 30}, {100}, s);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    try {
        fit_sandia({}, 100, 1);
        return 3;
    } catch (const std::invalid_argument &) {
    }
    return report(15, 217);
}
