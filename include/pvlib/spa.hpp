#pragma once
#include <array>
#include <vector>
// Scalar SPA from pvlib-python 0.16.1. See LICENSE.pvlib.
namespace pvlib::spa {
// Angles in degrees except uterm (radians). Julian dates in days, time in
// Unix seconds, delta T in seconds, radius in AU and altitude in metres.
// Mean obliquity is in arcseconds. Equation of time returns minutes.
struct Nutation {
    double longitude, obliquity;
};
struct Position {
    double apparent_zenith, zenith, apparent_elevation, elevation, azimuth, equation_of_time;
};
double julian_day_dt(int year, int month, int day, int hour, int minute, int second,
                     int microsecond);
Nutation longitude_obliquity_nutation(double c, double x0, double x1, double x2, double x3,
                                      double x4);
double calculate_deltat(int year, int month);

double julian_day(double unixtime);
double julian_ephemeris_day(double julian_day, double delta_t);
double julian_century(double julian_day);
double julian_ephemeris_century(double julian_ephemeris_day);
double julian_ephemeris_millennium(double julian_ephemeris_century);
double heliocentric_longitude(double jme);
double heliocentric_latitude(double jme);
double heliocentric_radius_vector(double jme);
double geocentric_longitude(double heliocentric_longitude);
double geocentric_latitude(double heliocentric_latitude);
double mean_elongation(double julian_ephemeris_century);
double mean_anomaly_sun(double julian_ephemeris_century);
double mean_anomaly_moon(double julian_ephemeris_century);
double moon_argument_latitude(double julian_ephemeris_century);
double moon_ascending_longitude(double julian_ephemeris_century);
double mean_ecliptic_obliquity(double julian_ephemeris_millennium);
double true_ecliptic_obliquity(double mean_ecliptic_obliquity, double obliquity_nutation);
double aberration_correction(double earth_radius_vector);
double apparent_sun_longitude(double geocentric_longitude, double longitude_nutation,
                              double aberration_correction);
double mean_sidereal_time(double julian_day, double julian_century);
double apparent_sidereal_time(double mean_sidereal_time, double longitude_nutation,
                              double true_ecliptic_obliquity);
double geocentric_sun_right_ascension(double apparent_sun_longitude, double true_ecliptic_obliquity,
                                      double geocentric_latitude);
double geocentric_sun_declination(double apparent_sun_longitude, double true_ecliptic_obliquity,
                                  double geocentric_latitude);
double local_hour_angle(double apparent_sidereal_time, double observer_longitude,
                        double sun_right_ascension);
double equatorial_horizontal_parallax(double earth_radius_vector);
double uterm(double observer_latitude);
double xterm(double u, double observer_latitude, double observer_elevation);
double yterm(double u, double observer_latitude, double observer_elevation);
double parallax_sun_right_ascension(double xterm, double equatorial_horizontal_parallax,
                                    double local_hour_angle, double geocentric_sun_declination);
double topocentric_sun_right_ascension(double geocentric_sun_right_ascension,
                                       double parallax_sun_right_ascension);
double topocentric_sun_declination(double geocentric_sun_declination, double xterm, double yterm,
                                   double equatorial_horizontal_parallax,
                                   double parallax_sun_right_ascension, double local_hour_angle);
double topocentric_local_hour_angle(double local_hour_angle, double parallax_sun_right_ascension);
double topocentric_elevation_angle_without_atmosphere(double observer_latitude,
                                                      double topocentric_sun_declination,
                                                      double topocentric_local_hour_angle);
double atmospheric_refraction_correction(double local_pressure, double local_temp,
                                         double topocentric_elevation_angle_wo_atmosphere,
                                         double atmos_refract);
double topocentric_elevation_angle(double topocentric_elevation_angle_without_atmosphere,
                                   double atmospheric_refraction_correction);
double topocentric_zenith_angle(double topocentric_elevation_angle);
double topocentric_astronomers_azimuth(double topocentric_local_hour_angle,
                                       double topocentric_sun_declination,
                                       double observer_latitude);
double topocentric_azimuth_angle(double topocentric_astronomers_azimuth);
double sun_mean_longitude(double julian_ephemeris_millennium);
double equation_of_time(double sun_mean_longitude, double geocentric_sun_right_ascension,
                        double longitude_nutation, double true_ecliptic_obliquity);

// Pressure in millibars, temperature in degrees C, refraction in degrees.
Position solar_position(double seconds, double latitude, double longitude, double altitude,
                        double pressure, double temperature, double delta_t, double atmos_refract);
double earthsun_distance(double seconds, double delta_t);
} // namespace pvlib::spa
namespace pvlib::solarposition {
// Scalar UTC wrapper. Pressure in Pa. Zero atmos_refract uses the upstream default.
spa::Position spa_python(double seconds, double latitude, double longitude, double altitude = 0,
                         double pressure = 101325, double temperature = 12, double delta_t = 67,
                         double atmos_refract = .5667);
double nrel_earthsun_distance(double seconds, double delta_t = 67);
} // namespace pvlib::solarposition

namespace pvlib::spa {
// UTC seconds for the selected UTC date. Missing sunrise or sunset is NaN.
struct Events {
    double transit, sunrise, sunset;
};
// First argument must be midnight UTC. Latitude north and longitude east in degrees.
Events transit_sunrise_sunset(double midnight, double latitude, double longitude, double delta_t);

double sum_mult_cos_add_mult(const std::vector<std::array<double, 3>> &terms, double t);
enum class BatchMode { position, sst, esd };
// Component-major rows like the Python loop, NumPy and Numba backends.
// Supply one delta T or one per time. Pressure in mbar.
std::vector<std::vector<double>>
solar_position_loop(const std::vector<double> &seconds, const std::vector<double> &delta_t,
                    double latitude, double longitude, double elevation, double pressure,
                    double temperature, double refraction, BatchMode mode = BatchMode::position);
} // namespace pvlib::spa
