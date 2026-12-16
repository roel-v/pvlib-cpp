#pragma once
#include <cmath>
#include <numbers>

// Scalar degree functions from pvlib-python 0.16.1 tools.py. See LICENSE.pvlib.
namespace pvlib::tools {
namespace detail {

using std::numbers::pi;
constexpr double radians = pi / 180;
constexpr double degrees = 180 / pi;

}

// Angles in degrees. Tangent at odd multiples of 90 is numerically singular.
inline double cosd(double angle)
{
	return std::cos(angle * detail::radians);
}

inline double sind(double angle)
{
	return std::sin(angle * detail::radians);
}

inline double tand(double angle)
{
	return std::tan(angle * detail::radians);
}

// Principal angles in degrees. Inverse sine and cosine require [-1,1].
inline double asind(double number)
{
	return std::asin(number) * detail::degrees;
}

inline double acosd(double number)
{
	return std::acos(number) * detail::degrees;
}

inline double atand(double number)
{
	return std::atan(number) * detail::degrees;
}

}
