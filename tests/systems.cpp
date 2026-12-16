#include <pvlib/systems.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvsystem;
#include "data/systems/cases.inc"
    try {
        s.pvwatts_dc({800}, {25});
        return 1;
    } catch (const std::invalid_argument &) {
    }
    try {
        s.get_ac("adr", {1, 2}, {3, 4});
        return 1;
    } catch (const std::invalid_argument &) {
    }
    return report(11, 48);
}
