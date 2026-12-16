#include <pvlib/iam.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::iam;
    if (!(std::abs(martin_ruiz(60, 1e20) - .5) < 1e-14))
        return 1;
#include "data/iam/cases.inc"
    try { martin_ruiz(45,0); return 2; }
    catch (const std::invalid_argument&) {}
    return report(9,412);
}
