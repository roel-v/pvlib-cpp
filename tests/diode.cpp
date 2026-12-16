#include <pvlib/singlediode.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::singlediode;
    using namespace pvlib::pvsystem;
    // The ratio is too small for 1 + ratio to differ from 1.
    if (!(estimate_voc(1e-20, 1, 1) > 0))
        return 1;
#include "data/diode/cases.inc"
    return report(29,455);
}
