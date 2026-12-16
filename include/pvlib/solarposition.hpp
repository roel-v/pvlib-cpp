#pragma once
#include <pvlib/pvlib.hpp>

namespace pvlib::solarposition {
// Day of year 1..366. Equation of time in minutes and declinations in radians.
double equation_of_time_spencer71(int day);
double equation_of_time_pvcdrom(int day);
double declination_spencer71(int day);
double declination_cooper69(int day);
// All inputs and outputs in radians. East of solar noon has negative hour angle.
double solar_zenith_analytical(double latitude, double hourangle, double declination);
double solar_azimuth_analytical(double latitude, double hourangle, double declination,
                                double zenith);
} // namespace pvlib::solarposition

#include <pvlib/spa.hpp>
namespace pvlib::solarposition {
// Scalar UTC seconds, degrees north and east, equation of time in minutes.
// Event fields are UTC Unix seconds. Polar rise and set can be NaN.
double hour_angle(double seconds, double longitude, double equation_of_time);
spa::Events sun_rise_set_transit_spa(double seconds, double latitude, double longitude,
                                     double delta_t = 67);
// Declination in radians.
spa::Events sun_rise_set_transit_geometric(double seconds, double latitude, double longitude,
                                           double declination, double equation_of_time);
struct Ephemeris {
    double apparent_elevation, elevation, azimuth, apparent_zenith, zenith, solar_time;
};
// 1900-2100 UTC, Pa and degrees C. Angles in degrees, solar time in hours.
Ephemeris ephemeris(double seconds, double latitude, double longitude, double pressure = 101325,
                    double temperature = 12);
} // namespace pvlib::solarposition
