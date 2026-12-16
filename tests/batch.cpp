#include <pvlib/spa.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::spa;
#include "data/batch/cases.inc"

    return report(4, 63);
}
