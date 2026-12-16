#include <pvlib/ivtools.hpp>
#include "scalar_check.hpp"
using namespace pvlib::ivtools;
Sweep sweep(OperatingPoint d, pvlib::pvsystem::Diode p, double endpoint) {
    Sweep s{d, {}};
    for (int j = 0; j < 300; ++j) {
        double v = j == 299 ? d.v_oc : j * (d.v_oc / 299.);
        s.curve.voltage.push_back(v);
        s.curve.current.push_back(
            j == 299 ? endpoint : pvlib::pvsystem::i_from_v(v, p.il, p.i0, p.rs, p.rsh, p.a));
    }
    return s;
}
int main() {
#include "data/multifit/cases.inc"
    return report(28, 298);
}
