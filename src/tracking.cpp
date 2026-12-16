// From pvlib-python 0.16.1 shading.py and tracking.py. See LICENSE.pvlib.
#include <pvlib/tracking.hpp>
#include <pvlib/tools.hpp>
#include <pvlib/irradiance.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
namespace pvlib::shading {
using namespace tools;
double ground_angle(double t, double g, double h) {
    return std::atan2(g * h * sind(t), g * h * cosd(t) + 1) * tools::detail::degrees;
}
double masking_angle(double t, double g, double h) {
    return atand(g * (1 - h) * sind(t) / (1 - g * (1 - h) * cosd(t)));
}
double masking_angle_passias(double t, double g) {
    double s = sind(t), c = cosd(t), x = 1 / g;
    double angle = -x * s * std::log(std::abs(2 * x * c - (x * x + 1))) / 2 +
                   (x * c - 1) * std::atan((x * c - 1) / (x * s)) + (1 - x * c) * std::atan(c / s) +
                   x * std::log(x) * s;
    return std::isfinite(angle) ? angle * tools::detail::degrees : 0;
}
double sky_diffuse_passias(double m) {
    double c = cosd(m / 2);
    return 1 - c * c;
}
double projected_solar_zenith_angle(double z, double a, double t, double axis) {
    double x = sind(z) * sind(a), y = sind(z) * cosd(a);
    double xp = x * cosd(axis) - y * sind(axis),
           zp = x * sind(axis) * sind(t) + y * sind(t) * cosd(axis) + cosd(z) * cosd(t);
    return std::atan2(xp, zp) * tools::detail::degrees;
}
double shaded_fraction1d(double z, double a, double axis, double rotation, double width,
                         double pitch, double tilt, double offset, double slope,
                         std::optional<double> other) {
    double p = projected_solar_zenith_angle(z, a, tilt, axis), one = other.value_or(rotation) - p,
           two = rotation - p;
    double den = std::abs(cosd(two)), sign = (p > 0) - (p < 0);
    double f = .5 + std::abs(cosd(one)) / den / 2 +
               sign * offset / width / den * (sind(two) - sind(one)) -
               pitch / width * cosd(p - slope) / den / cosd(slope);
    return std::clamp(f, 0., 1.);
}
double direct_martinez(double poa, double direct, double fraction, double shaded, double total) {
    double factor = (1 - fraction) * (1 - std::ceil(shaded) / (1 + total));
    return 1 - (direct * factor + (poa - direct)) / poa;
}
} // namespace pvlib::shading
namespace pvlib::tracking {
using namespace tools;
double calc_axis_tilt(double a, double t, double axis) { return atand(cosd(axis - a) * tand(t)); }
double calc_cross_axis_tilt(double a, double t, double axis, double b) {
    double d = axis - a, x = sind(d) * cosd(b) * cosd(t),
           y = sind(b) * sind(t) + cosd(d) * cosd(b) * cosd(t), z = -sind(d) * sind(t) * cosd(b);
    return asind(((x * cosd(d) - y * sind(d)) * sind(b) + z * cosd(b)) /
                 std::hypot(x, y, z));
}
Orientation calc_surface_orientation(double theta, double tilt, double axis) {
    double t = acosd(cosd(theta) * cosd(tilt));
    double x = sind(-axis) * sind(-tilt) * cosd(theta) + cosd(-axis) * sind(theta);
    double y = sind(-axis) * sind(theta) - cosd(-axis) * sind(-tilt) * cosd(theta);
    double a = std::fmod(t == 0 ? axis - 90 : std::atan2(x, y) * tools::detail::degrees, 360.);
    return {t, a < 0 ? a + 360 : a};
}
Tracking singleaxis(double z, double a, double tilt, double axis, double limit, bool back, double g,
                    double cross) {
    return singleaxis(z, a, tilt, axis, {-limit, limit}, back, g, cross);
}
Tracking singleaxis(double z, double a, double tilt, double axis, std::array<double, 2> limits,
                    bool back, double g, double cross) {
    double theta = z > 90 ? std::numeric_limits<double>::quiet_NaN()
                          : shading::projected_solar_zenith_angle(z, a, tilt, axis);
    if (back) {
        double d = std::abs(1 / (g * cosd(cross)) * cosd(theta - cross));
        if (d < 1)
            theta -= ((theta > 0) - (theta < 0)) * acosd(d);
    }
    theta = std::min(std::max(theta, limits[0]), limits[1]);
    auto [t, az] = calc_surface_orientation(theta, tilt, axis);
    return {theta, irradiance::aoi(t, az, z, a), az, t};
}
} // namespace pvlib::tracking
