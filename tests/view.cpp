#include <pvlib/bifacial.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::bifacial;
#include "data/view/cases.inc"
    return report(7,176);
}
