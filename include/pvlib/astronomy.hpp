#pragma once
#include <pvlib/spa.hpp>
#include <functional>
#include <map>
#include <string>
namespace pvlib::solarposition {
struct Observer {
    double latitude = 0, longitude = 0, altitude = 0, pressure = 101325, temperature = 12;
    std::string horizon = "+0:00";
};
// Callback accepts Pa and Dublin Julian days. Return raw PyEphem radians,
// distance in AU, or event date in Dublin Julian days.
using EphemEngine = std::function<double(const Observer &, double, std::string)>;
struct EphemPosition {
    double apparent_elevation, apparent_azimuth, elevation, azimuth, apparent_zenith, zenith;
};
EphemPosition pyephem(const EphemEngine &, double utc, Observer);
double pyephem_earthsun_distance(const EphemEngine &, double utc);
spa::Events sun_rise_set_transit_ephem(const EphemEngine &, double utc, const Observer &,
                                       std::string direction = "next");
double calc_time(const EphemEngine &, double lower, double upper, const Observer &,
                 std::string attribute, double value, double xtol = 1e-12);
using Raw = std::map<std::string, double>;
using SpaEngine = std::function<Raw(const Raw &)>;
Raw spa_c(const SpaEngine &, double utc, const Observer &, double delta_t = 67, bool raw = false);
} // namespace pvlib::solarposition
