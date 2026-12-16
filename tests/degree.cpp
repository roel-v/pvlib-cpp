#include <pvlib/tools.hpp>
#include "scalar_check.hpp"

int main() {
    using namespace pvlib::tools;
    // Degree conversion and invalid inverse arguments from NumPy test_umath.
    check("axes", 0, cosd(180), -1);
    check("axes", 1, sind(-90), -1);
    check("axes", 2, acosd(-1), 180);
    check("axes", 3, asind(-1), -90);
#include "data/degree/cases.inc"
    return report(7, 184);
}
