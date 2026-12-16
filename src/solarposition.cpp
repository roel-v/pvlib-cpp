// Adapted from pvlib-python 0.16.1 solarposition.py. See LICENSE.pvlib.
#include <pvlib/solarposition.hpp>
#include <cmath>
#include <chrono>

namespace pvlib::solarposition {
namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double step = 2 * pi / 365;
double day_angle(int day) { return step * (day - 1); }
} // namespace

double equation_of_time_spencer71(int day) {
    const double b = day_angle(day);
    return 720 / pi *
           (.0000075 + .001868 * std::cos(b) - .032077 * std::sin(b) - .014615 * std::cos(2 * b) -
            .040849 * std::sin(2 * b));
}

double equation_of_time_pvcdrom(int day) {
    const double b = day_angle(day) - step * 80;
    return 9.87 * std::sin(2 * b) - 7.53 * std::cos(b) - 1.5 * std::sin(b);
}

double declination_spencer71(int day) {
    const double b = day_angle(day);
    return .006918 - .399912 * std::cos(b) + .070257 * std::sin(b) - .006758 * std::cos(2 * b) +
           .000907 * std::sin(2 * b) - .002697 * std::cos(3 * b) + .00148 * std::sin(3 * b);
}

double declination_cooper69(int day) {
    return 23.45 * std::sin(day_angle(day) + step * 285) * (pi / 180);
}

double solar_zenith_analytical(double lat, double hour, double dec) {
    return std::acos(std::cos(dec) * std::cos(lat) * std::cos(hour) +
                     std::sin(dec) * std::sin(lat));
}

double solar_azimuth_analytical(double lat, double hour, double dec, double zenith) {
    if (std::isnan(hour))
        return hour;
    const double denominator = std::sin(zenith) * std::cos(lat);
    double c = std::abs(denominator) <= 1e-8
                   ? 1
                   : (std::cos(zenith) * std::sin(lat) - std::sin(dec)) / denominator;
    if (std::abs(c - 1) <= 1e-8)
        c = 1;
    if (std::abs(c + 1) <= 1e-8)
        c = -1;
    return ((hour > 0) - (hour < 0)) * std::acos(c) + pi;
}
} // namespace pvlib::solarposition

#include <pvlib/tools.hpp>
#include <stdexcept>
namespace pvlib::solarposition {
namespace {
double midnight(double seconds) { return std::floor(seconds / 86400) * 86400; }
double modulo(double x) { return x - 360 * std::floor(x / 360); }
} // namespace

double hour_angle(double seconds, double lon, double eot) {
    return 15 * ((seconds - midnight(seconds)) / 3600 - 12) + lon + eot / 4;
}

spa::Events sun_rise_set_transit_spa(double seconds, double lat, double lon, double dt) {
    return spa::transit_sunrise_sunset(midnight(seconds), lat, lon, dt);
}

spa::Events sun_rise_set_transit_geometric(double seconds, double lat, double lon, double dec,
                                           double eot) {
    const double angle = tools::acosd(-std::tan(dec) * tools::tand(lat));
    const auto event = [&](double h) {
        return midnight(seconds) + ((h - lon - eot / 4) / 15 + 12) * 3600;
    };
    return {event(0), event(-angle), event(angle)};
}

Ephemeris ephemeris(double seconds, double lat, double lon, double pressure, double temperature) {
    using namespace pvlib::tools;
    if (!(seconds >= -2208988800. && seconds < 4133980800.))
        throw std::out_of_range("Expected UTC 1900-2100");
    namespace ch = std::chrono;
    const ch::sys_time<ch::duration<double>> stamp{ch::duration<double>{seconds}};
    const auto date = ch::floor<ch::days>(stamp);
    const auto year = ch::year_month_day{date}.year();
    const auto days = (date - ch::sys_days{year / ch::January / 1}).count();
    const double hours = (seconds - midnight(seconds)) / 3600;
    const int yr = int(year) - 1900;
    const double epoch0 = 365 * yr + std::floor((yr - 1) / 4.) - .5 + days + 1;
    const double t = epoch0 / 36525;
    const double gmst = 6 / 24. + 38 / 1440. + (45.836 + 8640184.542 * t + .0929 * t * t) / 86400;
    const double sidereal = modulo(
        360 + modulo(360 * (gmst - std::floor(gmst)) + 360 * (1.0027379093 * hours / 24)) + lon);
    const double epoch = epoch0 + hours / 24, c = epoch / 36525;
    const double obl = 23.452294 - .0130125 * c - 1.64e-6 * c * c + 5.03e-7 * c * c * c;
    const double peri = 281.22083 + 4.70684e-5 * epoch + .000453 * c * c + 3e-6 * c * c * c;
    const double mean = modulo(358.47583 + .985600267 * epoch - .00015 * c * c - 3e-6 * c * c * c);
    const double ecc = .01675104 - 4.18e-5 * c - 1.26e-7 * c * c;
    double anomaly = mean, previous = 0;
    while (std::abs(anomaly - previous) > .0001) {
        previous = anomaly;
        anomaly = mean + (180 / pi) * ecc * sind(previous);
    }
    const double true_anomaly =
        2 * modulo(atand(std::sqrt((1 + ecc) / (1 - ecc)) * tand(anomaly / 2)));
    const double lambda = modulo(peri + true_anomaly) - 20 / 3600.;
    const double dec = std::asin(sind(obl) * sind(lambda));
    const double right = std::atan2(cosd(obl) * sind(lambda), cosd(lambda)) * (180 / pi);
    const double h = sidereal - right;
    const double az =
        modulo(std::atan2(-sind(h), cosd(lat) * std::tan(dec) - sind(lat) * cosd(h)) * (180 / pi));
    const double el = asind(cosd(lat) * std::cos(dec) * cosd(h) + sind(lat) * std::sin(dec));
    const double tangent = tand(el);
    double refraction = 0;
    if (el > 5 && el <= 85)
        refraction = 58.1 / tangent - .07 / std::pow(tangent, 3) + .000086 / std::pow(tangent, 5);
    else if (el > -.575 && el <= 5)
        refraction = el * (-518.2 + el * (103.4 + el * (-12.79 + el * .711))) + 1735;
    else if (el > -1 && el <= -.575)
        refraction = -20.774 / tangent;
    const double apparent =
        el + refraction * 283 / (273 + temperature) * (pressure / 101325) / 3600;
    return {apparent,      el,      az,
            90 - apparent, 90 - el, (180 + h - (std::abs(h) > 180 ? 360 : 0)) / 15};
}
} // namespace pvlib::solarposition
