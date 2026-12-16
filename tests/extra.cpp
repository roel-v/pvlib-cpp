#include <pvlib/irradiance.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::irradiance;
#include "data/extra/cases.inc"
    try { get_extra_radiation(300,1366.1,"invalid"); return 2; }
    catch (const std::invalid_argument&) {}
    return report(1,42);
}
