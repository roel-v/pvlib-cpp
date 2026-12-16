#include <pvlib/atmosphere.hpp>
#include "scalar_check.hpp"

template<class Error, class F>
bool rejects(F f) {
    try { f(); } catch (const Error&) { return true; }
    return false;
}

int main() {
    using namespace pvlib::atmosphere;
    if (get_relative_airmass(45, "KaStEnYoUnG1989") != get_relative_airmass(45, "kastenyoung1989"))
        return 1;
#include "data/atmosphere/cases.inc"
    if (!rejects<std::invalid_argument>([]{ get_relative_airmass(0, "invalid"); }) ||
        !rejects<std::invalid_argument>([]{ windspeed_powerlaw(10, 5, 10); }) ||
        !rejects<std::invalid_argument>([]{ windspeed_powerlaw(10, 5, 10, 1.2, "surf"); }) ||
        !rejects<std::out_of_range>([]{ windspeed_powerlaw(10, 5, 10, {}, "not_an_exponent"); }))
        return 2;
    check("humidity", 0, rh_from_tdew(20, 20), 100);
    check("humidity", 1, tdew_from_rh(20, rh_from_tdew(20, 15)), 15);
    if (!(rh_from_tdew(20, 5) < rh_from_tdew(20, 15) && rh_from_tdew(20, 10) < 100))
        return 3;
    return report(13, 152);
}
