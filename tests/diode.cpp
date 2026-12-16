#include <pvlib/singlediode.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::singlediode;
    using namespace pvlib::pvsystem;
#include "data/diode/cases.inc"
    return report(29,455);
}
