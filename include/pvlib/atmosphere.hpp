#pragma once
#include <array>
#include <optional>
#include <string_view>

namespace pvlib::atmosphere {
// Pressure in Pa and altitude in m, standard atmosphere.
double pres2alt(double pressure);
double alt2pres(double altitude);
double get_absolute_airmass(double airmass_relative, double pressure = 101325);
// Degrees. Use true zenith for Young 1994 and Young-Irvine, apparent otherwise.
// Returns NaN beyond 90 degrees. Unknown models throw invalid_argument.
double get_relative_airmass(double zenith, std::string_view model = "kastenyoung1989");

// Temperatures in degrees C, relative humidity in percent, precipitable water in cm.
double gueymard94_pw(double temp_air, double relative_humidity);
using Magnus = std::array<double, 3>;
constexpr Magnus wmo{6.112, 17.62, 243.12};
double rh_from_tdew(double temp_air, double temp_dew, Magnus coeff = wmo);
double tdew_from_rh(double temp_air, double relative_humidity, Magnus coeff = wmo);

// Optical depths and turbidity are dimensionless. Wavelengths in nm.
double bird_hulstrom80_aod_bb(double aod380, double aod500);
double kasten96_lt(double airmass_absolute, double precipitable_water, double aod_bb);
double angstrom_aod_at_lambda(double aod0, double lambda0, double alpha = 1.14, double lambda1 = 700);
double angstrom_alpha(double aod1, double lambda1, double aod2, double lambda2);

// Wind in m/s, heights in metres. Specify exactly one exponent or surface type.
double windspeed_powerlaw(double wind_speed_reference, double height_reference, double height_desired,
                          std::optional<double> exponent = {},
                          std::optional<std::string_view> surface_type = {});
}
