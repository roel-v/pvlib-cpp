#include <pvlib/pvarray.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvarray;
    using namespace pvlib::pvsystem;
#include "data/modules/cases.inc"
    auto partial = m;
    partial.erase("IXO");
    if (!std::isnan(sapm(1000, 25, partial).i_x))
        return 2;
    try {
        huld(1000, 25, 100, "unknown");
        return 3;
    } catch (const std::invalid_argument &) {
    }
    return report(23, 489);
}
