#include <pvlib/ivtools.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::ivtools;
#include "data/spec/cases.inc"
    try {
        fit_desoto(31., 8.71, 38.3, 9.43, .005658, -.13788, 10);
        return 2;
    } catch (const std::runtime_error &) {
    }
    return report(17, 40);
}
