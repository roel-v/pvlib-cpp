#include <pvlib/spa.hpp>
#include "scalar_check.hpp"

int main() {
    using namespace pvlib::spa;
    const auto apparent_zenith = [](auto... args) {
        return pvlib::solarposition::spa_python(args...).apparent_zenith;
    };
    const auto apparent_elevation = [](auto... args) {
        return pvlib::solarposition::spa_python(args...).apparent_elevation;
    };
    const auto zenith = [](auto... args) {
        return pvlib::solarposition::spa_python(args...).zenith;
    };
    const auto elevation = [](auto... args) {
        return pvlib::solarposition::spa_python(args...).elevation;
    };
    const auto azimuth = [](auto... args) {
        return pvlib::solarposition::spa_python(args...).azimuth;
    };
    const auto full_eot = [](auto... args) {
        return pvlib::solarposition::spa_python(args...).equation_of_time;
    };
#include "data/spa_math/cases.inc"
    const auto n = longitude_obliquity_nutation(.037927819916852, 17185.861179, 1722.893218,
                                                18234.075703, 18420.071012, 51.686951);
    if (!(std::abs(n.longitude + .00399840) < 1e-6 && std::abs(n.obliquity - .00166657) < 1e-6))
        return 2;
    const auto p = solar_position(1066419030, 39.742476, -105.1786, 1830.14, 820, 11, 67, .5667);
    if (!(std::abs(p.apparent_zenith - 50.11162) < 1e-5 &&
          std::abs(p.elevation - 39.872046) < 1e-6 && std::abs(p.azimuth - 194.340241) < 1e-6))
        return 3;
    return report(48, 377);
}
