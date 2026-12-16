// Adapted from pvlib-python 0.16.1 atmosphere.py. See LICENSE.pvlib.
#include <pvlib/atmosphere.hpp>
#include <pvlib/tools.hpp>
#include "ascii.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>

namespace pvlib::atmosphere {

double pres2alt(double p)
{
	return 44331.5 - 4946.62 * std::pow(p, .190263);
}

double alt2pres(double h)
{
	return 100 * std::pow((44331.514 - h) / 11880.516, 1 / .1902632);
}

double get_absolute_airmass(double am, double p)
{
	return am * p / 101325;
}

double get_relative_airmass(double z, std::string_view model)
{
	const auto name = ascii::lower_copy(model);
	if (z > 90) {
		z = std::numeric_limits<double>::quiet_NaN();
	}
	const double c = tools::cosd(z);
	if (name == "kastenyoung1989") {
		return 1 / (c + .50572 * std::pow(6.07995 + (90 - z), -1.6364));
	}
	if (name == "kasten1966") {
		return 1 / (c + .15 * std::pow(93.885 - z, -1.253));
	}
	if (name == "simple") {
		return 1 / c;
	}
	if (name == "pickering2002") {
		return 1 / tools::sind(90 - z + 244 / (165 + 47 * std::pow(90 - z, 1.1)));
	}
	if (name == "youngirvine1967") {
		const double sec = 1 / c;
		return sec * (1 - .0012 * (sec * sec - 1));
	}
	if (name == "young1994") {
		return (1.002432 * c * c + .148386 * c + .0096467) / (c * c * c + .149864 * c * c + .0102963 * c + .000303978);
	}
	if (name == "gueymard1993") {
		return 1 / (c + .00176759 * z * std::pow(94.37515 - z, -1.21563));
	}
	if (name == "gueymard2003") {
		return 1 / (c + .48353 * std::pow(z, .095846) / std::pow(96.741 - z, 1.754));
	}
	throw std::invalid_argument("Unknown relative air mass model: " + name);
}

double gueymard94_pw(double air, double rh)
{
	const double t = air + 273.15, theta = t / 273.15, u = 100 / t;
	const double height = .4976 + 1.5265 * theta + std::exp(13.6897 * theta - 14.9188 * theta * theta * theta);
	const double density = 216.7 * rh / (100 * t) * std::exp(22.33 - 49.14 * u - 10.922 * u * u - .39015 * t / 100);
	return std::max(.1 * height * density, .1);
}

double rh_from_tdew(double air, double dew, Magnus c)
{
	const auto vapour = [c](double t) { return c[0] * std::exp(c[1] * t / (c[2] + t)); };
	return 100 * (vapour(dew) / vapour(air));
}

double tdew_from_rh(double air, double rh, Magnus c)
{
	const double term = c[1] * air / (c[2] + air) + std::log(rh / 100);
	return c[2] * term / (c[1] - term);
}

double bird_hulstrom80_aod_bb(double a, double b)
{
	return .27583 * a + .35 * b;
}

double kasten96_lt(double am, double water, double aod)
{
	const double dry = -.101 + .235 * std::pow(am, -.16);
	const double wet = .112 * std::pow(am, -.55) * std::pow(water, .34);
	return -(9.4 + .9 * am) * std::log(std::exp(-am * (dry + wet + aod))) / am;
}

double angstrom_aod_at_lambda(double a, double l0, double alpha, double l1)
{
	return a * std::pow(l1 / l0, -alpha);
}

double angstrom_alpha(double a, double l1, double b, double l2)
{
	return -std::log(a / b) / std::log(l1 / l2);
}

double windspeed_powerlaw(double speed, double from, double to, std::optional<double> exponent,
	std::optional<std::string_view> surface)
{
	static const std::map<std::string_view, double> exponents{
		{ "unstable_air_above_open_water_surface", .06 },
		{ "neutral_air_above_open_water_surface", .10 },
		{ "stable_air_above_open_water_surface", .27 },
		{ "unstable_air_above_flat_open_coast", .11 },
		{ "neutral_air_above_flat_open_coast", .16 },
		{ "stable_air_above_flat_open_coast", .40 },
		{ "unstable_air_above_human_inhabited_areas", .27 },
		{ "neutral_air_above_human_inhabited_areas", .34 },
		{ "stable_air_above_human_inhabited_areas", .60 }
	};
	if (surface.has_value() == exponent.has_value()) {
		throw std::invalid_argument("Specify either surface_type or exponent");
	}
	const double wind = speed * std::pow(to / from, surface ? exponents.at(*surface) : *exponent);
	return wind < 0 ? std::numeric_limits<double>::quiet_NaN() : wind;
}

}
