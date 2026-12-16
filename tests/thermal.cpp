#include <pvlib/temperature.hpp>
#include <pvlib/pvsystem.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::temperature;
    using namespace pvlib::pvsystem;
    if (pvwatts_losses_from({}) != pvwatts_losses() ||
        pvwatts_losses_from({.snow = 12}) != pvwatts_losses(2, 3, 12))
        return 4;
#include "data/thermal/cases.inc"
    try {
        ross(1000, 30);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    try {
        ross(1000, 30, 50, .03);
        return 3;
    } catch (const std::invalid_argument &) {
    }
    try {
        noct_sam(1000, 25, 1, 45, .2, {}, .9, 3);
        return 4;
    } catch (const std::invalid_argument &) {
    }
    return report(29, 301);
}
