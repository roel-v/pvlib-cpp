#include <pvlib/spectrum.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::spectrum;
#include "data/modifiers/cases.inc"
    try {
        spectral_factor_jrc(1, 1);
        return 1;
    } catch (const std::invalid_argument &) {
    }
    try {
        spectral_factor_pvspec(1, 1, "asi", {1, 2, 3});
        return 1;
    } catch (const std::invalid_argument &) {
    }
    return report(5, 126);
}
