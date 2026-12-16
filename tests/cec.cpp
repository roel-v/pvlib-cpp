#include <pvlib/cec.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::ivtools;
#include "data/cec/cases.inc"
    try {
        fit_cec_sam("polySi", .45, 5.25, .55, 5.5, .00275, .00275, .0055, 1);
        return 2;
    } catch (const std::runtime_error &) {
    }
    return report(6, 6);
}
