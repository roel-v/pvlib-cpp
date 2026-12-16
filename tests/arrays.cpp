#include <pvlib/arrays.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvsystem;
#include "data/arrays/cases.inc"

    return report(12, 66);
}
