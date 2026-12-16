#include <pvlib/modelchain.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::modelchain;
    using namespace pvlib::pvsystem;
    Location site(32, -111, 700);
#include "data/pipeline/cases.inc"
    return report(4, 180);
}
