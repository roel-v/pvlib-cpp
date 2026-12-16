#include <pvlib/ivtools.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::ivtools;
#include "data/curves/cases.inc"
    try {
        fit_sandia_simple({0, 1, 2}, {1, 1, 1});
        return 2;
    } catch (const std::runtime_error &) {
    }
    try {
        // Repeated voltages make the intercept and slope columns dependent.
        fit_sandia_simple({1, 1, 1}, {3, 2, 1});
        return 3;
    } catch (const std::runtime_error &e) {
        if (std::string(e.what()) != "Rank deficient fit")
            return 4;
    }
    return report(14, 69);
}
