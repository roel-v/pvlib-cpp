#include <pvlib/iam.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::iam;
    Curve scaled = [](double a) { return 2 * a; };
    auto convert = [&](std::string_view s, std::vector<double> p, std::string_view t, bool fix,
                       double tol, bool w) {
        return pvlib::iam::convert(s, p, t, w ? scaled : Curve{}, fix, tol);
    };
    auto fit = [&](std::vector<double> a, std::vector<double> v, std::string_view t, bool w) {
        return pvlib::iam::fit(a, v, t, w ? scaled : Curve{});
    };
#include "data/calibration/cases.inc"
    try {
        pvlib::iam::convert("ashrae", {.1}, "physical", [](double) { return missing; });
        return 2;
    } catch (const std::runtime_error &) {
    }
    try {
        pvlib::iam::convert("physical", {.1}, "ashrae");
        return 3;
    } catch (const std::invalid_argument &) {
    }
    return report(10, 34);
}
