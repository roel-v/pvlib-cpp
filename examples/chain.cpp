#include <pvlib/pvlib.hpp>
#include <iostream>

int main() {
    using namespace pvlib;
    const auto sun = irradiance::erbs(800, 35, 172);
    const auto plane = irradiance::get_total_irradiance(30, 180, 35, 165, sun.dni, 800, sun.dhi);
    const double cell = temperature::pvsyst_cell(plane.poa_global, 20);
    const double effective = 0.95 * plane.poa_global; // illustrative caller-supplied factor
    std::cout << plane.poa_global << " W/m^2, " << cell << " deg C, "
              << pvsystem::pvwatts_dc(effective, cell, 400, -0.004) << " W DC\n";
}
