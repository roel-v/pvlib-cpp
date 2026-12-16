#include <pvlib/irradiance.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::irradiance;
#include "data/perez/cases.inc"
	try {
		get_sky_diffuse(30, 180, 60, 180, 600, 400, 100, {}, {}, "perez");
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		get_sky_diffuse(30, 180, 60, 180, 600, 400, 100, {}, {}, "bad");
		return 3;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		sky_components(30, 180, 60, 180, 600, 400, 100, {}, {}, "king");
		return 4;
	}
	catch (const std::invalid_argument&) {
	}
	return report(17, 432);
}
