// Scalar translation of pvlib-python v0.16.1 pvlib/spa.py.
// Created by Tony Lorenzo (@alorenzo175), Univ. of Arizona, 2015.
// See LICENSE.pvlib and THIRD_PARTY.md.
#include <pvlib/spa.hpp>
#include <pvlib/pvlib.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace pvlib::spa {
namespace {
#include "spa_tables.inc"

double rad(double degrees) { return degrees * tools::detail::radians; }
double deg(double radians) { return radians * tools::detail::degrees; }

double wrap(double degrees) {
    double angle = std::fmod(degrees, 360.0);
    if (angle < 0)
        angle += 360;
    return angle == 360 ? 0 : angle;
}

template <std::size_t N> double series(const double (&terms)[N][3], double t) {
    double sum = 0;
    for (const auto &term : terms)
        sum += term[0] * std::cos(term[1] + term[2] * t);
    return sum;
}

} // namespace
Nutation longitude_obliquity_nutation(double c, double x0, double x1, double x2, double x3,
                                      double x4) {
    const double arguments[] = {x0, x1, x2, x3, x4};
    double psi = 0, eps = 0;
    for (const auto &term : nutation_terms) {
        double angle = 0;
        for (int i = 0; i < 5; ++i)
            angle += term[i] * arguments[i];
        psi += (term[5] + term[6] * c) * std::sin(rad(angle));
        eps += (term[7] + term[8] * c) * std::cos(rad(angle));
    }
    return {psi / 36000000, eps / 36000000};
}

double julian_day_dt(int year, int month, int day, int hour, int minute, int second,
                     int microsecond) {
    if (month <= 2) {
        --year;
        month += 12;
    }
    const int century = year / 100;
    const double fraction = (microsecond / 1e6 + (second + minute * 60 + hour * 3600)) / 86400;
    const double jd =
        int(365.25 * (year + 4716)) + int(30.6001 * (month + 1)) + (day + fraction) - 1524.5;
    return jd > 2299160 ? jd + (2 - century + century / 4) : jd;
}
// Piecewise polynomials for years -1999 through 3000.
double calculate_deltat(int year, int month) {
    const double y = year + (month - .5) / 12;

    if (year < -500)
        return -20 + 32 * std::pow((y - 1820) / 100, 2);
    if ((-500 <= year) && (year < 500))
        return 10583.6 - 1014.41 * (y / 100) + 33.78311 * std::pow(y / 100, 2) -
               5.952053 * std::pow(y / 100, 3) - 0.1798452 * std::pow(y / 100, 4) +
               0.022174192 * std::pow(y / 100, 5) + 0.0090316521 * std::pow(y / 100, 6);
    if ((500 <= year) && (year < 1600))
        return 1574.2 - 556.01 * ((y - 1000) / 100) + 71.23472 * std::pow((y - 1000) / 100, 2) +
               0.319781 * std::pow((y - 1000) / 100, 3) -
               0.8503463 * std::pow((y - 1000) / 100, 4) -
               0.005050998 * std::pow((y - 1000) / 100, 5) +
               0.0083572073 * std::pow((y - 1000) / 100, 6);
    if ((1600 <= year) && (year < 1700))
        return 120 - 0.9808 * (y - 1600) - 0.01532 * std::pow(y - 1600, 2) +
               std::pow(y - 1600, 3) / 7129;
    if ((1700 <= year) && (year < 1800))
        return 8.83 + 0.1603 * (y - 1700) - 0.0059285 * std::pow(y - 1700, 2) +
               0.00013336 * std::pow(y - 1700, 3) - std::pow(y - 1700, 4) / 1174000;
    if ((1800 <= year) && (year < 1860))
        return 13.72 - 0.332447 * (y - 1800) + 0.0068612 * std::pow(y - 1800, 2) +
               0.0041116 * std::pow(y - 1800, 3) - 0.00037436 * std::pow(y - 1800, 4) +
               1.21272e-05 * std::pow(y - 1800, 5) - 1.699e-07 * std::pow(y - 1800, 6) +
               8.75e-10 * std::pow(y - 1800, 7);
    if ((1860 <= year) && (year < 1900))
        return 7.62 + 0.5737 * (y - 1860) - 0.251754 * std::pow(y - 1860, 2) +
               0.01680668 * std::pow(y - 1860, 3) - 0.0004473624 * std::pow(y - 1860, 4) +
               std::pow(y - 1860, 5) / 233174;
    if ((1900 <= year) && (year < 1920))
        return -2.79 + 1.494119 * (y - 1900) - 0.0598939 * std::pow(y - 1900, 2) +
               0.0061966 * std::pow(y - 1900, 3) - 0.000197 * std::pow(y - 1900, 4);
    if ((1920 <= year) && (year < 1941))
        return 21.2 + 0.84493 * (y - 1920) - 0.0761 * std::pow(y - 1920, 2) +
               0.0020936 * std::pow(y - 1920, 3);
    if ((1941 <= year) && (year < 1961))
        return 29.07 + 0.407 * (y - 1950) - std::pow(y - 1950, 2) / 233 +
               std::pow(y - 1950, 3) / 2547;
    if ((1961 <= year) && (year < 1986))
        return 45.45 + 1.067 * (y - 1975) - std::pow(y - 1975, 2) / 260 -
               std::pow(y - 1975, 3) / 718;
    if ((1986 <= year) && (year < 2005))
        return 63.86 + 0.3345 * (y - 2000) - 0.060374 * std::pow(y - 2000, 2) +
               0.0017275 * std::pow(y - 2000, 3) + 0.000651814 * std::pow(y - 2000, 4) +
               2.373599e-05 * std::pow(y - 2000, 5);
    if ((2005 <= year) && (year < 2050))
        return 62.92 + 0.32217 * (y - 2000) + 0.005589 * std::pow(y - 2000, 2);
    if ((2050 <= year) && (year < 2150))
        return -20 + 32 * std::pow((y - 1820) / 100, 2) - 0.5628 * (2150 - y);
    if (year >= 2150)
        return -20 + 32 * std::pow((y - 1820) / 100, 2);
    return 0;
}
double julian_day(double unixtime) {
    const double jd = unixtime * 1.0 / 86400 + 2440587.5;
    return jd;
}
double julian_ephemeris_day(double julian_day, double delta_t) {
    const double jde = julian_day + delta_t * 1.0 / 86400;
    return jde;
}
double julian_century(double julian_day) {
    const double jc = (julian_day - 2451545) * 1.0 / 36525;
    return jc;
}
double julian_ephemeris_century(double julian_ephemeris_day) {
    const double jce = (julian_ephemeris_day - 2451545) * 1.0 / 36525;
    return jce;
}
double julian_ephemeris_millennium(double julian_ephemeris_century) {
    const double jme = julian_ephemeris_century * 1.0 / 10;
    return jme;
}
double heliocentric_longitude(double jme) {
    const double l0 = series(L0, jme);
    const double l1 = series(L1, jme);
    const double l2 = series(L2, jme);
    const double l3 = series(L3, jme);
    const double l4 = series(L4, jme);
    const double l5 = series(L5, jme);
    const double l_rad = (l0 + l1 * jme + l2 * std::pow(jme, 2) + l3 * std::pow(jme, 3) +
                          l4 * std::pow(jme, 4) + l5 * std::pow(jme, 5)) /
                         std::pow(10, 8);
    const double l = deg(l_rad);
    return wrap(l);
}
double heliocentric_latitude(double jme) {
    const double b0 = series(B0, jme);
    const double b1 = series(B1, jme);
    const double b_rad = (b0 + b1 * jme) / std::pow(10, 8);
    const double b = deg(b_rad);
    return b;
}
double heliocentric_radius_vector(double jme) {
    const double r0 = series(R0, jme);
    const double r1 = series(R1, jme);
    const double r2 = series(R2, jme);
    const double r3 = series(R3, jme);
    const double r4 = series(R4, jme);
    const double r =
        (r0 + r1 * jme + r2 * std::pow(jme, 2) + r3 * std::pow(jme, 3) + r4 * std::pow(jme, 4)) /
        std::pow(10, 8);
    return r;
}
double geocentric_longitude(double heliocentric_longitude) {
    const double theta = heliocentric_longitude + 180.0;
    return wrap(theta);
}
double geocentric_latitude(double heliocentric_latitude) {
    const double beta = -1.0 * heliocentric_latitude;
    return beta;
}
double mean_elongation(double julian_ephemeris_century) {
    const double x0 = 297.85036 + 445267.11148 * julian_ephemeris_century -
                      0.0019142 * std::pow(julian_ephemeris_century, 2) +
                      std::pow(julian_ephemeris_century, 3) / 189474;
    return x0;
}
double mean_anomaly_sun(double julian_ephemeris_century) {
    const double x1 = 357.52772 + 35999.05034 * julian_ephemeris_century -
                      0.0001603 * std::pow(julian_ephemeris_century, 2) -
                      std::pow(julian_ephemeris_century, 3) / 300000;
    return x1;
}
double mean_anomaly_moon(double julian_ephemeris_century) {
    const double x2 = 134.96298 + 477198.867398 * julian_ephemeris_century +
                      0.0086972 * std::pow(julian_ephemeris_century, 2) +
                      std::pow(julian_ephemeris_century, 3) / 56250;
    return x2;
}
double moon_argument_latitude(double julian_ephemeris_century) {
    const double x3 = 93.27191 + 483202.017538 * julian_ephemeris_century -
                      0.0036825 * std::pow(julian_ephemeris_century, 2) +
                      std::pow(julian_ephemeris_century, 3) / 327270;
    return x3;
}
double moon_ascending_longitude(double julian_ephemeris_century) {
    const double x4 = 125.04452 - 1934.136261 * julian_ephemeris_century +
                      0.0020708 * std::pow(julian_ephemeris_century, 2) +
                      std::pow(julian_ephemeris_century, 3) / 450000;
    return x4;
}
double mean_ecliptic_obliquity(double julian_ephemeris_millennium) {
    const double U = 1.0 * julian_ephemeris_millennium / 10;
    const double e0 = 84381.448 - 4680.93 * U - 1.55 * std::pow(U, 2) + 1999.25 * std::pow(U, 3) -
                      51.38 * std::pow(U, 4) - 249.67 * std::pow(U, 5) - 39.05 * std::pow(U, 6) +
                      7.12 * std::pow(U, 7) + 27.87 * std::pow(U, 8) + 5.79 * std::pow(U, 9) +
                      2.45 * std::pow(U, 10);
    return e0;
}
double true_ecliptic_obliquity(double mean_ecliptic_obliquity, double obliquity_nutation) {
    const double e0 = mean_ecliptic_obliquity;
    const double deleps = obliquity_nutation;
    const double e = e0 * 1.0 / 3600 + deleps;
    return e;
}
double aberration_correction(double earth_radius_vector) {
    const double deltau = -20.4898 / (3600 * earth_radius_vector);
    return deltau;
}
double apparent_sun_longitude(double geocentric_longitude, double longitude_nutation,
                              double aberration_correction) {
    const double lamd = geocentric_longitude + longitude_nutation + aberration_correction;
    return lamd;
}
double mean_sidereal_time(double julian_day, double julian_century) {
    const double v0 = 280.46061837 + 360.98564736629 * (julian_day - 2451545) +
                      0.000387933 * std::pow(julian_century, 2) -
                      std::pow(julian_century, 3) / 38710000;
    return wrap(v0);
}
double apparent_sidereal_time(double mean_sidereal_time, double longitude_nutation,
                              double true_ecliptic_obliquity) {
    const double v =
        mean_sidereal_time + longitude_nutation * std::cos(rad(true_ecliptic_obliquity));
    return v;
}
double geocentric_sun_right_ascension(double apparent_sun_longitude, double true_ecliptic_obliquity,
                                      double geocentric_latitude) {
    const double true_ecliptic_obliquity_rad = rad(true_ecliptic_obliquity);
    const double apparent_sun_longitude_rad = rad(apparent_sun_longitude);
    const double num =
        std::sin(apparent_sun_longitude_rad) * std::cos(true_ecliptic_obliquity_rad) -
        std::tan(rad(geocentric_latitude)) * std::sin(true_ecliptic_obliquity_rad);
    const double alpha = deg(std::atan2(num, std::cos(apparent_sun_longitude_rad)));
    return wrap(alpha);
}
double geocentric_sun_declination(double apparent_sun_longitude, double true_ecliptic_obliquity,
                                  double geocentric_latitude) {
    const double geocentric_latitude_rad = rad(geocentric_latitude);
    const double true_ecliptic_obliquity_rad = rad(true_ecliptic_obliquity);
    const double delta =
        deg(std::asin(std::sin(geocentric_latitude_rad) * std::cos(true_ecliptic_obliquity_rad) +
                      std::cos(geocentric_latitude_rad) * std::sin(true_ecliptic_obliquity_rad) *
                          std::sin(rad(apparent_sun_longitude))));
    return delta;
}
double local_hour_angle(double apparent_sidereal_time, double observer_longitude,
                        double sun_right_ascension) {
    const double H = apparent_sidereal_time + observer_longitude - sun_right_ascension;
    return wrap(H);
}
double equatorial_horizontal_parallax(double earth_radius_vector) {
    const double xi = 8.794 / (3600 * earth_radius_vector);
    return xi;
}
double uterm(double observer_latitude) {
    const double u = std::atan(0.99664719 * std::tan(rad(observer_latitude)));
    return u;
}
double xterm(double u, double observer_latitude, double observer_elevation) {
    const double x = std::cos(u) + observer_elevation / 6378140 * std::cos(rad(observer_latitude));
    return x;
}
double yterm(double u, double observer_latitude, double observer_elevation) {
    const double y =
        0.99664719 * std::sin(u) + observer_elevation / 6378140 * std::sin(rad(observer_latitude));
    return y;
}
double parallax_sun_right_ascension(double xterm, double equatorial_horizontal_parallax,
                                    double local_hour_angle, double geocentric_sun_declination) {
    const double equatorial_horizontal_parallax_rad = rad(equatorial_horizontal_parallax);
    const double local_hour_angle_rad = rad(local_hour_angle);
    const double num =
        -xterm * std::sin(equatorial_horizontal_parallax_rad) * std::sin(local_hour_angle_rad);
    const double denom =
        std::cos(rad(geocentric_sun_declination)) -
        xterm * std::sin(equatorial_horizontal_parallax_rad) * std::cos(local_hour_angle_rad);
    const double delta_alpha = deg(std::atan2(num, denom));
    return delta_alpha;
}
double topocentric_sun_right_ascension(double geocentric_sun_right_ascension,
                                       double parallax_sun_right_ascension) {
    const double alpha_prime = geocentric_sun_right_ascension + parallax_sun_right_ascension;
    return alpha_prime;
}
double topocentric_sun_declination(double geocentric_sun_declination, double xterm, double yterm,
                                   double equatorial_horizontal_parallax,
                                   double parallax_sun_right_ascension, double local_hour_angle) {
    const double geocentric_sun_declination_rad = rad(geocentric_sun_declination);
    const double equatorial_horizontal_parallax_rad = rad(equatorial_horizontal_parallax);
    const double num = (std::sin(geocentric_sun_declination_rad) -
                        yterm * std::sin(equatorial_horizontal_parallax_rad)) *
                       std::cos(rad(parallax_sun_right_ascension));
    const double denom =
        std::cos(geocentric_sun_declination_rad) -
        xterm * std::sin(equatorial_horizontal_parallax_rad) * std::cos(rad(local_hour_angle));
    const double delta = deg(std::atan2(num, denom));
    return delta;
}
double topocentric_local_hour_angle(double local_hour_angle, double parallax_sun_right_ascension) {
    const double H_prime = local_hour_angle - parallax_sun_right_ascension;
    return H_prime;
}
double topocentric_elevation_angle_without_atmosphere(double observer_latitude,
                                                      double topocentric_sun_declination,
                                                      double topocentric_local_hour_angle) {
    const double observer_latitude_rad = rad(observer_latitude);
    const double topocentric_sun_declination_rad = rad(topocentric_sun_declination);
    const double e0 = deg(std::asin(
        std::clamp(std::sin(observer_latitude_rad) * std::sin(topocentric_sun_declination_rad) +
                       std::cos(observer_latitude_rad) * std::cos(topocentric_sun_declination_rad) *
                           std::cos(rad(topocentric_local_hour_angle)),
                   -1.0, 1.0)));
    return e0;
}
double atmospheric_refraction_correction(double local_pressure, double local_temp,
                                         double topocentric_elevation_angle_wo_atmosphere,
                                         double atmos_refract) {
    const double enabled =
        topocentric_elevation_angle_wo_atmosphere >= -1.0 * (0.26667 + atmos_refract);
    const double delta_e =
        local_pressure / 1010.0 * (283.0 / (273 + local_temp)) * 1.02 /
        (60 * std::tan(rad(topocentric_elevation_angle_wo_atmosphere +
                           10.3 / (topocentric_elevation_angle_wo_atmosphere + 5.11)))) *
        enabled;
    return delta_e;
}
double topocentric_elevation_angle(double topocentric_elevation_angle_without_atmosphere,
                                   double atmospheric_refraction_correction) {
    const double e =
        topocentric_elevation_angle_without_atmosphere + atmospheric_refraction_correction;
    return e;
}
double topocentric_zenith_angle(double topocentric_elevation_angle) {
    const double theta = 90 - topocentric_elevation_angle;
    return theta;
}
double topocentric_astronomers_azimuth(double topocentric_local_hour_angle,
                                       double topocentric_sun_declination,
                                       double observer_latitude) {
    const double topocentric_local_hour_angle_rad = rad(topocentric_local_hour_angle);
    const double observer_latitude_rad = rad(observer_latitude);
    const double num = std::sin(topocentric_local_hour_angle_rad);
    const double denom =
        std::cos(topocentric_local_hour_angle_rad) * std::sin(observer_latitude_rad) -
        std::tan(rad(topocentric_sun_declination)) * std::cos(observer_latitude_rad);
    const double gamma = deg(std::atan2(num, denom));
    return wrap(gamma);
}
double topocentric_azimuth_angle(double topocentric_astronomers_azimuth) {
    const double phi = topocentric_astronomers_azimuth + 180;
    return wrap(phi);
}
double sun_mean_longitude(double julian_ephemeris_millennium) {
    const double M = 280.4664567 + 360007.6982779 * julian_ephemeris_millennium +
                     0.03032028 * std::pow(julian_ephemeris_millennium, 2) +
                     std::pow(julian_ephemeris_millennium, 3) / 49931 -
                     std::pow(julian_ephemeris_millennium, 4) / 15300 -
                     std::pow(julian_ephemeris_millennium, 5) / 2000000;
    return M;
}
double equation_of_time(double sun_mean_longitude, double geocentric_sun_right_ascension,
                        double longitude_nutation, double true_ecliptic_obliquity) {
    const double minutes = 4 * wrap(sun_mean_longitude - .0057183 - geocentric_sun_right_ascension +
                                    longitude_nutation * std::cos(rad(true_ecliptic_obliquity)));
    return minutes > 20 ? minutes - 1440 : minutes;
}
namespace {
struct Sky {
    double sidereal, ascension, declination, radius, minutes;
};

Sky sky(double seconds, double dt) {
    const double jd = julian_day(seconds);
    const double c = julian_ephemeris_century(julian_ephemeris_day(jd, dt));
    const double m = julian_ephemeris_millennium(c);
    const double r = heliocentric_radius_vector(m);
    const double beta = geocentric_latitude(heliocentric_latitude(m));
    const double theta = geocentric_longitude(heliocentric_longitude(m));
    const auto n = longitude_obliquity_nutation(c, mean_elongation(c), mean_anomaly_sun(c),
                                                mean_anomaly_moon(c), moon_argument_latitude(c),
                                                moon_ascending_longitude(c));
    const double eps = true_ecliptic_obliquity(mean_ecliptic_obliquity(m), n.obliquity);
    const double lambda = apparent_sun_longitude(theta, n.longitude, aberration_correction(r));
    const double v =
        apparent_sidereal_time(mean_sidereal_time(jd, julian_century(jd)), n.longitude, eps);
    const double a = geocentric_sun_right_ascension(lambda, eps, beta);
    return {v, a, geocentric_sun_declination(lambda, eps, beta), r,
            equation_of_time(sun_mean_longitude(m), a, n.longitude, eps)};
}

solarposition::SolarPosition observe(Sky sun, double lat, double lon, double alt) {
    const double h = local_hour_angle(sun.sidereal, lon, sun.ascension);
    const double xi = equatorial_horizontal_parallax(sun.radius);
    const double u = uterm(lat), x = xterm(u, lat, alt), y = yterm(u, lat, alt);
    const double da = parallax_sun_right_ascension(x, xi, h, sun.declination);
    const double dec = topocentric_sun_declination(sun.declination, x, y, xi, da, h);
    const double hp = topocentric_local_hour_angle(h, da);
    const double el = topocentric_elevation_angle_without_atmosphere(lat, dec, hp);
    const double az = topocentric_azimuth_angle(topocentric_astronomers_azimuth(hp, dec, lat));
    return {topocentric_zenith_angle(el), el, az};
}
} // namespace

Position solar_position(double seconds, double lat, double lon, double alt, double pressure,
                        double temperature, double delta_t, double atmos_refract) {
    const auto sun = sky(seconds, delta_t);
    const auto pos = observe(sun, lat, lon, alt);
    const double correction =
        atmospheric_refraction_correction(pressure, temperature, pos.elevation, atmos_refract);
    const double el = topocentric_elevation_angle(pos.elevation, correction);
    return {topocentric_zenith_angle(el), pos.zenith, el, pos.elevation, pos.azimuth, sun.minutes};
}

double earthsun_distance(double seconds, double dt) {
    const double c = julian_ephemeris_century(julian_ephemeris_day(julian_day(seconds), dt));
    return heliocentric_radius_vector(julian_ephemeris_millennium(c));
}
} // namespace pvlib::spa

namespace pvlib::solarposition {
SolarPosition get_solarposition(double seconds, double lat, double lon, double alt, double dt) {
    return spa::observe(spa::sky(seconds, dt), lat, lon, alt);
}

spa::Position spa_python(double seconds, double lat, double lon, double alt, double pressure,
                         double temp, double dt, double refraction) {
    return spa::solar_position(seconds, lat, lon, alt, pressure / 100, temp, dt,
                               refraction == 0 ? .5667 : refraction);
}

double nrel_earthsun_distance(double seconds, double dt) {
    return spa::earthsun_distance(seconds, dt);
}
} // namespace pvlib::solarposition

#include <stdexcept>
namespace pvlib::spa {
Events transit_sunrise_sunset(double midnight, double lat, double lon, double dt) {
    if (std::fmod(midnight, 86400) != 0)
        throw std::invalid_argument("Expected midnight UTC");
    const double v = sky(midnight, dt).sidereal;
    const auto prev = sky(midnight - dt - 86400, dt), current = sky(midnight - dt, dt),
               next = sky(midnight - dt + 86400, dt);
    const auto fraction = [](double x) { return x - std::floor(x); };
    const double m0 = fraction((current.ascension - lon - v) / 360);
    const double dec = rad(current.declination);
    const double arg = (std::sin(rad(-.8333)) - std::sin(rad(lat)) * std::sin(dec)) /
                       (std::cos(rad(lat)) * std::cos(dec));
    const double half_day = std::fmod(deg(std::acos(arg)), 180) / 360;

    // Preserve pvlib's wrap handling for differences of adjacent ephemerides.
    const auto diff = [&](double d) { return std::abs(d) > 2 ? fraction(d) : d; };
    const auto event = [&](double time, bool transit) {
        const double m = fraction(time), n = m + dt / 86400;
        const auto interpolate = [&](double left, double center, double right) {
            const double a = diff(center - left), b = diff(right - center);
            return center + n * (a + b + (b - a) * n) / 2;
        };
        const double alpha = interpolate(prev.ascension, current.ascension, next.ascension);
        double h = wrap(v + 360.985647 * m + lon - alpha);
        if (h >= 180)
            h -= 360;
        if (transit)
            return midnight + (m - h / 360) * 86400;
        const double delta = interpolate(prev.declination, current.declination, next.declination);
        const double elevation = topocentric_elevation_angle_without_atmosphere(lat, delta, h);
        const double correction = (elevation + .8333) / (360 * std::cos(rad(delta)) *
                                                         std::cos(rad(lat)) * std::sin(rad(h)));
        return midnight + (m + correction) * 86400 + std::floor(time) * 86400;
    };
    return {event(m0, true), event(m0 - half_day, false), event(m0 + half_day, false)};
}

double sum_mult_cos_add_mult(const std::vector<std::array<double, 3>> &terms, double t) {
    double sum = 0;
    for (auto &x : terms)
        sum += x[0] * std::cos(x[1] + x[2] * t);
    return sum;
}
std::vector<std::vector<double>> solar_position_loop(const std::vector<double> &times,
                                                     const std::vector<double> &dt, double lat,
                                                     double lon, double elev, double pressure,
                                                     double temp, double refraction,
                                                     BatchMode mode) {
    if (dt.size() != 1 && dt.size() != times.size())
        throw std::invalid_argument("Delta T length");
    std::vector<std::vector<double>> out(mode == BatchMode::position ? 6
                                         : mode == BatchMode::sst    ? 3
                                                                     : 1,
                                         std::vector<double>(times.size()));
    for (size_t i = 0; i < times.size(); ++i) {
        double t = times[i], delta = dt.size() == 1 ? dt[0] : dt[i];
        if (mode == BatchMode::esd)
            out[0][i] = earthsun_distance(t, delta);
        else if (mode == BatchMode::sst) {
            auto p = sky(t, delta);
            out[0][i] = p.sidereal;
            out[1][i] = p.ascension;
            out[2][i] = p.declination;
        } else {
            auto p = solar_position(t, lat, lon, elev, pressure, temp, delta, refraction);
            out[0][i] = p.apparent_zenith;
            out[1][i] = p.zenith;
            out[2][i] = p.apparent_elevation;
            out[3][i] = p.elevation;
            out[4][i] = p.azimuth;
            out[5][i] = p.equation_of_time;
        }
    }
    return out;
}
} // namespace pvlib::spa
