#include <pvlib/solarposition.hpp>
#include "scalar_check.hpp"

int main() {
    using namespace pvlib::solarposition;
#include "data/analytical/cases.inc"
    return report(6, 570);
}
