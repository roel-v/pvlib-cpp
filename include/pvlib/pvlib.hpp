#pragma once

// Scalar preconditions (unchecked): finite inputs, irradiances in W/m^2,
// angles in degrees, tilt and geometric zenith in [0,180], azimuth clockwise
// from north (wrap allowed). Use nonnegative irradiances except signed GHI.
namespace pvlib::irradiance {

// Spencer normal extraterrestrial irradiance, day 1..366, positive constant.
double get_extra_radiation(int day, double solar_constant = 1366.1);

// Dimensionless. Positive extra radiation, cosine floor in (0,1], cap >= 0.
double clearness_index(double ghi, double solar_zenith, double extra_radiation,
                       double min_cos_zenith = 0.065, double max_clearness_index = 2);

struct Erbs { double dni, dhi, kt; };
// Day 1..366, same cosine floor, cutoff in [0,90). kt is capped at one.
Erbs erbs(double ghi, double zenith, int day, double min_cos_zenith = 0.065,
          double max_zenith = 87);

// Signed incidence cosine in [-1,1].
double aoi_projection(double surface_tilt, double surface_azimuth,
                      double solar_zenith, double solar_azimuth);
// Direct plane irradiance, clipped at zero.
double beam_component(double surface_tilt, double surface_azimuth,
                      double solar_zenith, double solar_azimuth, double dni);
// Diffuse plane irradiances. DHI may also be signed for negative GHI fallback.
double isotropic(double surface_tilt, double dhi);
double get_ground_diffuse(double surface_tilt, double ghi, double albedo = 0.25);

struct Poa {
    double poa_global, poa_direct, poa_diffuse, poa_sky_diffuse, poa_ground_diffuse;
};
// Isotropic sky only. Both ground models take numeric albedo in [0,1].
Poa get_total_irradiance(double surface_tilt, double surface_azimuth,
                         double solar_zenith, double solar_azimuth,
                         double dni, double ghi, double dhi, double albedo = 0.25);
}

namespace pvlib::temperature {
// Incident W/m^2, air and result in deg C, wind >= 0 m/s, fractions in [0,1].
// u_c > 0 in W/(m^2 K), u_v >= 0 in W/(m^2 K) per m/s.
double pvsyst_cell(double poa_global, double temp_air, double wind_speed = 1,
                   double u_c = 29, double u_v = 0, double module_efficiency = 0.1,
                   double alpha_absorption = 0.9);
}

namespace pvlib::pvsystem {
// Effective W/m^2, temperatures in deg C, positive rating and result units W,
// gamma per deg C. Basic uncapped model only (k=None, cap_adjustment=False).
double pvwatts_dc(double effective_irradiance, double temp_cell, double pdc0,
                  double gamma_pdc, double temp_ref = 25);
}

namespace pvlib::solarposition {
// Geometric topocentric degrees without atmospheric refraction. Azimuth runs
// clockwise from north [0,360) and is indeterminate at zenith and nadir.
struct SolarPosition { double zenith, elevation, azimuth; };

// Scalar SPA. Use finite UTC Unix seconds (fractional seconds allowed, no leap
// seconds), latitude [-90,90] north, longitude [-180,180] east, altitude in
// metres above sea level and delta_t = TT - UT1 in seconds. Inputs unchecked.
SolarPosition get_solarposition(double unix_seconds, double latitude, double longitude,
                                double altitude = 0, double delta_t = 67);
}
