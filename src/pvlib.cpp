// Translated from pvlib-python v0.16.1. See LICENSE.pvlib and THIRD_PARTY.md.
#include <pvlib/irradiance.hpp>
#include <pvlib/spa.hpp>
#include <stdexcept>
#include <string>
#include <cctype>
#include <algorithm>
#include <cmath>

namespace pvlib::irradiance {
namespace {
constexpr double pi = 3.14159265358979323846;
double cosd(double x) { return std::cos(x * (pi / 180)); }
double sind(double x) { return std::sin(x * (pi / 180)); }
}

double get_extra_radiation(int day, double solar_constant) {
    return get_extra_radiation(day, solar_constant, "spencer");
}

double get_extra_radiation(double day, double solar_constant, std::string_view method,
                            int epoch_year, double delta_t) {
    std::string key(method);
    for (char& ch : key)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (key == "asce")
        return solar_constant * (1 + .033 * std::cos(2 * pi / 365 * day));
    if (key == "nrel") {
        if (epoch_year < 1 || epoch_year > 9999)
            throw std::invalid_argument("Invalid Gregorian year");
        auto days_before = [](int y) {
            --y;
            return 365*y + y/4 - y/100 + y/400;
        };
        const double seconds = (days_before(epoch_year) - days_before(1970) + day - 1) * 86400;
        const double r = solarposition::nrel_earthsun_distance(seconds, delta_t);
        return solar_constant / (r*r);
    }
    if (key != "spencer")
        throw std::invalid_argument("Unknown extraterrestrial radiation method");
    const double b = 2 * pi / 365 * (day - 1);
    return solar_constant * (1.00011 + 0.034221 * std::cos(b) + 0.00128 * std::sin(b)
                             + 0.000719 * std::cos(2*b) + 0.000077 * std::sin(2*b));
}

double clearness_index(double ghi, double z, double extra, double floor, double cap) {
    return std::clamp(ghi / (extra * std::max(cosd(z), floor)), 0.0, cap);
}

Erbs erbs(double ghi, double z, int day, double floor, double cutoff) {
    const double k = clearness_index(ghi, z, get_extra_radiation(day), floor, 1);
    double fraction = 1 - 0.09*k;
    if (k > 0.8)
        fraction = 0.165;
    else if (k > 0.22)
        fraction = 0.9511 - 0.1604*k + 4.388*k*k - 16.638*k*k*k + 12.336*k*k*k*k;

    const double dhi = fraction * ghi;
    // The cosine floor applies only to kt.
    const double dni = (ghi - dhi) / cosd(z);
    if (z > cutoff || ghi < 0 || dni < 0)
        return {0, ghi, k};
    return {dni, dhi, k};
}

double aoi_projection(double tilt, double facing, double z, double az) {
    return std::clamp(cosd(tilt)*cosd(z) + sind(tilt)*sind(z)*cosd(az-facing), -1.0, 1.0);
}

double beam_component(double tilt, double facing, double z, double az, double dni) {
    return std::max(dni * aoi_projection(tilt, facing, z, az), 0.0);
}

double isotropic(double tilt, double dhi) {
    return dhi * (1 + cosd(tilt)) * 0.5;
}

double get_ground_diffuse(double tilt, double ghi, double albedo) {
    return ghi * albedo * (1 - cosd(tilt)) * 0.5;
}

Poa get_total_irradiance(double tilt, double facing, double z, double az,
                         double dni, double ghi, double dhi, double albedo) {
    const double sky = isotropic(tilt, dhi);
    const double ground = get_ground_diffuse(tilt, ghi, albedo);
    const double aoi = std::acos(aoi_projection(tilt, facing, z, az)) * (180 / pi);
    const double direct = std::max(dni * cosd(aoi), 0.0);
    const double diffuse = sky + ground;
    return {direct + diffuse, direct, diffuse, sky, ground};
}
}

double pvlib::temperature::pvsyst_cell(double poa, double air, double wind,
                                       double uc, double uv, double efficiency, double alpha) {
    return air + poa * alpha * (1 - efficiency) / (uc + uv * wind);
}

double pvlib::pvsystem::pvwatts_dc(double effective, double cell, double rating,
                                  double gamma, double reference) {
    return effective * 0.001 * rating * (1 + gamma * (cell - reference));
}
