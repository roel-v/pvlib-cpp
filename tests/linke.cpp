#include <pvlib/clearsky.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    using namespace pvlib::clearsky;
#include "data/linke/cases.inc"
    try {
        linke_index(-91, 0);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    std::istringstream bad;
    try {
        read_linke(bad, 0, 0);
        return 3;
    } catch (const std::runtime_error &) {
    }
    if (argc == 2) {
        std::ifstream grid(argv[1], std::ios::binary);
        auto months = read_linke(grid, 32.125, -110.875);
        if (std::abs(lookup_linke_turbidity(months, 2014, 175) - 3.11803278689) > 1e-10)
            return 4;
    }
    return report(3, 110);
}
