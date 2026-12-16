#include <pvlib/modelchain.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::modelchain;
    using namespace pvlib::pvsystem;
    pvlib::location::Location site(32, -111, 700);
#include "data/selection/cases.inc"
    try {
        ModelChain invalid(PVSystem{}, site);
        return 1;
    } catch (const std::invalid_argument &) {
    }
    return report(5, 25);
}
