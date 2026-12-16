// Adapted from pvlib-python v0.16.1 albedo.py and irradiance.py. See LICENSE.pvlib.
#include <pvlib/irradiance.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <limits>
#include <map>
#include <stdexcept>

namespace pvlib::albedo {
double inland_water_dvoracek(double elevation, std::optional<std::string_view> condition,
                             std::optional<double> color, std::optional<double> roughness) {
    static const std::map<std::string_view, std::pair<double, double>> water{
        {"clear_water_no_waves", {.13, .29}},
        {"clear_water_ripples_up_to_2.5cm", {.16, .7}},
        {"clear_water_ripples_larger_than_2.5cm_occasional_whitecaps", {.23, 1.25}},
        {"clear_water_frequent_whitecaps", {.3, 2}},
        {"green_water_ripples_up_to_2.5cm", {.22, .7}},
        {"muddy_water_no_waves", {.19, .29}}};
    if (condition && !color && !roughness) {
        const auto values = water.at(*condition);
        color = values.first;
        roughness = values.second;
    } else if (condition || !color || !roughness) {
        throw std::invalid_argument("Provide a water condition or both coefficients");
    }
    return std::pow(*color, *roughness * tools::sind(std::max(elevation, 0.0)) + 1);
}
} // namespace pvlib::albedo

namespace pvlib::irradiance {
using tools::cosd;
using tools::sind;

double get_ground_diffuse(double tilt, double ghi, double, std::string_view surface) {
    static const std::map<std::string_view, double> albedos{
        {"urban", .18},       {"grass", .20},    {"fresh grass", .26}, {"soil", .17},
        {"sand", .40},        {"snow", .65},     {"fresh snow", .75},  {"asphalt", .12},
        {"concrete", .30},    {"aluminum", .85}, {"copper", .74},      {"fresh steel", .35},
        {"dirty steel", .08}, {"sea", .06}};
    return get_ground_diffuse(tilt, ghi, albedos.at(surface));
}

double aoi(double tilt, double facing, double z, double az) {
    return tools::acosd(aoi_projection(tilt, facing, z, az));
}

double klucher(double tilt, double facing, double dhi, double ghi, double z, double az) {
    const double projection = std::max(aoi_projection(tilt, facing, z, az), 0.);
    double f = 1 - std::pow(dhi / ghi, 2);
    if (std::isnan(f))
        f = 0;
    return isotropic(tilt, dhi) * (1 + f * std::pow(sind(tilt / 2), 3)) *
           (1 + f * projection * projection * std::pow(sind(z), 3));
}

namespace {
double ratio(double tilt, double facing, double z, double az) {
    return std::max(aoi_projection(tilt, facing, z, az), 0.) / std::max(cosd(z), .01745);
}
} // namespace

double haydavies(double tilt, double facing, double dhi, double dni, double extra,
                 std::optional<double> z, std::optional<double> az, std::optional<double> rb) {
    if (!rb) {
        if (!z || !az)
            throw std::invalid_argument("Missing solar angles or projection ratio");
        rb = ratio(tilt, facing, *z, *az);
    }
    const double ai = dni / extra;
    return std::max(isotropic(tilt, dhi * (1 - ai)), 0.) + std::max(dhi * (ai * (*rb)), 0.);
}

double reindl(double tilt, double facing, double dhi, double dni, double ghi, double extra,
              double z, double az) {
    const double ai = dni / extra;
    const double hb = std::max(dni * cosd(z), 0.);
    const double horizon = std::sqrt(ghi == 0 ? 0 : hb / ghi) * std::pow(sind(tilt / 2), 3);
    const double sky = (1 - ai) * ((1 + cosd(tilt)) / 2);
    return dhi * (sky + ai * ratio(tilt, facing, z, az) + sky * horizon);
}

double king(double tilt, double dhi, double ghi, double z) {
    return std::max(isotropic(tilt, dhi) + ghi * (.012 * z - .04) * (1 - cosd(tilt)) / 2, 0.);
}

double clearsky_index(double ghi, double clear, double cap) {
    if (!std::isfinite(ghi) || !std::isfinite(clear))
        return std::numeric_limits<double>::quiet_NaN();
    const double k = clear == 0 ? 0 : ghi / clear;
    return std::min(std::max(std::isfinite(k) ? k : 0., 0.), cap);
}

double clearness_index_zenith_independent(double kt, double am, double cap) {
    const double factor = 1.031 * std::exp(-1.4 / (.9 + 9.4 / am)) + .1;
    return std::min(std::max(kt / factor, 0.), cap);
}

double diffuse_par_spitters(double z, double fraction) {
    const double d = 1 - fraction * fraction;
    return (1 + .3 * d) * fraction / (1 + d * std::pow(cosd(z), 2) * std::pow(sind(z), 3));
}
} // namespace pvlib::irradiance

#include <pvlib/atmosphere.hpp>
#include <string>
namespace pvlib::irradiance {
namespace {
struct PerezTable {
    std::string_view name;
    double bins[8][6];
};
#include "perez_tables.inc"

// Quadratic de Boor recursion with clamped end knots.
double spline(double x, int column) {
    int i = 2;
    while (i < 9 && x >= knots[i + 1])
        ++i;
    double d[] = {coefficients[i - 2][column], coefficients[i - 1][column],
                  coefficients[i][column]};
    for (int level = 1; level <= 2; ++level) {
        for (int j = 2; j >= level; --j) {
            const int k = i + j - 2;
            const double a = (x - knots[k]) / (knots[k + 3 - level] - knots[k]);
            d[j] = (1 - a) * d[j - 1] + a * d[j];
        }
    }
    return d[2];
}

Sky perez_flux(double tilt, double facing, double dhi, double dni, double extra, double z,
               double az, double am, std::string_view model, bool continuous) {
    const double radians = z * tools::detail::radians;
    const double k = 1.041 * std::pow(radians, 3);
    double f1, f2;
    if (continuous) {
        if (z >= 90)
            am = atmosphere::get_relative_airmass(90);
        const double delta = dhi / (extra / am);
        const double fraction = dhi == 0 ? 0 : dni / (dhi + dni);
        const double x = fraction / (1 - k * (fraction - 1));
        f1 = std::clamp(spline(x, 0) + spline(x, 1) * delta + spline(x, 2) * radians, 0., .9);
        f2 = spline(x, 3) + spline(x, 4) * delta + spline(x, 5) * radians;
    } else {
        const auto *table = std::find_if(std::begin(tables), std::end(tables),
                                         [&](const PerezTable &t) { return t.name == model; });
        if (table == std::end(tables))
            throw std::out_of_range("Unknown Perez table");
        if (std::isnan(am))
            return {};
        const double eps = ((dhi + dni) / dhi + k) / (1 + k);
        constexpr double edges[] = {1.065, 1.23, 1.5, 1.95, 2.8, 4.5, 6.2};
        if (!(eps >= 0)) {
            const double nan = std::numeric_limits<double>::quiet_NaN();
            return {nan, nan, nan, nan};
        }
        const auto &c =
            table->bins[std::upper_bound(std::begin(edges), std::end(edges), eps) - edges];
        const double delta = dhi * am / extra;
        f1 = std::max(c[0] + c[1] * delta + c[2] * radians, 0.);
        f2 = c[3] + c[4] * delta + c[5] * radians;
    }
    const double a = std::max(aoi_projection(tilt, facing, z, az), 0.);
    const double iso = .5 * (1 - f1) * (1 + cosd(tilt));
    const double circum = f1 * a / std::max(cosd(z), cosd(85));
    const double horizon = f2 * sind(tilt);
    const double total = std::max(dhi * (iso + circum + horizon), 0.);
    if (!continuous && total == 0)
        return {};
    return {total, dhi * iso, dhi * circum, dhi * horizon};
}

std::string lower(std::string_view model) {
    std::string name(model);
    for (char &c : name)
        if ('A' <= c && c <= 'Z')
            c += 'a' - 'A';
    return name;
}
} // namespace

double perez(double t, double f, double d, double b, double extra, double z, double az, double am,
             std::string_view model) {
    return perez_flux(t, f, d, b, extra, z, az, am, model, false).poa_sky_diffuse;
}

double perez_driesse(double t, double f, double d, double b, double extra, double z, double az,
                     std::optional<double> am) {
    return perez_flux(t, f, d, b, extra, z, az, am ? *am : atmosphere::get_relative_airmass(z), {},
                      true)
        .poa_sky_diffuse;
}

Sky sky_components(double t, double f, double z, double az, double b, double g, double d,
                   std::optional<double> extra, std::optional<double> am, std::string_view model,
                   std::string_view table) {
    const auto name = lower(model);
    if (name == "isotropic") {
        const double sky = isotropic(t, d);
        return {sky, sky, 0, 0};
    }
    if (!extra)
        throw std::invalid_argument("A non-isotropic component model requires dni_extra");
    if (name == "perez" || name == "perez-driesse")
        return perez_flux(t, f, d, b, *extra, z, az, am ? *am : atmosphere::get_relative_airmass(z),
                          table, name == "perez-driesse");
    const double ai = b / (*extra);
    const double iso = (1 - ai) * ((1 + cosd(t)) / 2);
    const double circum = ai * ratio(t, f, z, az);
    if (name == "haydavies") {
        const double a = std::max(d * iso, 0.), c = std::max(d * circum, 0.);
        return {a + c, a, c, 0};
    }
    if (name == "reindl") {
        const double hb = std::max(b * cosd(z), 0.);
        const double h = iso * std::sqrt(g == 0 ? 0 : hb / g) * std::pow(sind(t / 2), 3);
        return {d * (iso + circum + h), d * iso, d * circum, d * h};
    }
    throw std::invalid_argument("Unsupported sky component model");
}

double get_sky_diffuse(double t, double f, double z, double az, double b, double g, double d,
                       std::optional<double> extra, std::optional<double> am,
                       std::string_view model, std::string_view table) {
    const auto name = lower(model);
    if (name == "king")
        return king(t, d, g, z);
    if (name == "klucher")
        return klucher(t, f, d, g, z, az);
    return sky_components(t, f, z, az, b, g, d, extra, am, name, table).poa_sky_diffuse;
}

Poa poa_components(double incidence, double dni, double sky, double ground) {
    const double direct = std::max(dni * cosd(incidence), 0.);
    return {direct + (sky + ground), direct, sky + ground, sky, ground};
}

Poa get_total_irradiance(double t, double f, double z, double az, double b, double g, double d,
                         std::optional<double> extra, std::optional<double> am, double albedo,
                         std::optional<std::string_view> surface, std::string_view model,
                         std::string_view table) {
    const double sky = get_sky_diffuse(t, f, z, az, b, g, d, extra, am, model, table);
    const double ground =
        surface ? get_ground_diffuse(t, g, albedo, *surface) : get_ground_diffuse(t, g, albedo);
    return poa_components(aoi(t, f, z, az), b, sky, ground);
}
} // namespace pvlib::irradiance
