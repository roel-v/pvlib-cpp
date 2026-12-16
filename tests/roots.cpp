#include <pvlib/singlediode.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvsystem;
    using pvlib::singlediode::bishop88_i_from_v;
    using pvlib::singlediode::bishop88_mpp;
    using pvlib::singlediode::bishop88_v_from_i;
#include "data/roots/cases.inc"
    try {
        i_from_v(2, 7, 6e-7, .1, 20, .5, "bad");
        return 2;
    } catch (const std::invalid_argument &) {
    }
    try {
        i_from_v(40, 7, 6e-7, .1, 20, .5, "brentq");
        return 3;
    } catch (const std::domain_error &) {
    }
    for (auto m : {"newton", "lambertw", "chandrupatla", "brentq"}) {
        double i = i_from_v(5, 7, 6e-7, .1, 20, .5, m);
        if (!(std::abs(v_from_i(i, 7, 6e-7, .1, 20, .5, m) - 5) < 1e-8))
            return 4;
    }
    return report(17, 328);
}
