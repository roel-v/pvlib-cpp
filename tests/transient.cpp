#include <pvlib/temperature.hpp>
#include <pvlib/pvsystem.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::temperature;
    using namespace pvlib::pvsystem;
#include "data/transient/cases.inc"
    try {
        fuentes({{0, 1000, 20, 1}, {0, 1000, 20, 1}}, 45);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    return report(3, 127);
}
