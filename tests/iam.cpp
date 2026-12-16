#include <pvlib/iam.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::iam;
    if (!(std::abs(martin_ruiz(60, 1e20) - .5) < 1e-14))
        return 1;
#include "data/iam/cases.inc"
    try { martin_ruiz(45,0); return 2; }
    catch (const std::invalid_argument&) {}
    for (auto method : {"linear", "slinear"}) {
        auto linear = [&](double t) { return interp(t, {10, 30}, {.75, .25}, method); };
        if (linear(-10) != .75 || linear(0) != 1 || linear(20) != .5 || linear(30) != .25 ||
            linear(50) != 0 || !std::isnan(linear(NAN)))
            return 3;
    }
    return report(9,412);
}
