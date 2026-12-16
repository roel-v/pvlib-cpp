#include <pvlib/ivtools.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::ivtools;
#include "data/iec/cases.inc"
    try {
        fit_pvsyst_iec61853_sandia_2025({}, 60);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    return report(11, 44);
}
