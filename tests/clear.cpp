#include <pvlib/clearsky.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::clearsky;
#include "data/clear/cases.inc"
    return report(11,306);
}
