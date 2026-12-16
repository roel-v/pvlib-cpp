#include <pvlib/tracking.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::tracking;
    using namespace pvlib::shading;
#include "data/geometry/cases.inc"
    return report(15,257);
}
