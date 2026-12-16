#include <pvlib/spectrum.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    using namespace pvlib::spectrum;
    std::istringstream csv(
        "synthetic\nwavelength,extraterrestrial,global,direct\n300,5,1,2\n400,6,4,0\n");
    auto standard = get_reference_spectra(csv, {200, 350, 410});
    try {
        average_photon_energy({{300, 400}, {1, -1}});
        return 1;
    } catch (const std::invalid_argument &) {
    }
#include "data/photons/cases.inc"
    return argc == 2 ? report(10, 1160) : report(7, 1157);
}
