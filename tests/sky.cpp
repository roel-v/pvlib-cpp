#include <pvlib/irradiance.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::irradiance;
	using pvlib::albedo::inland_water_dvoracek;
#include "data/sky/cases.inc"
	try {
		inland_water_dvoracek(45);
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		inland_water_dvoracek(45, "unknown");
		return 3;
	}
	catch (const std::out_of_range&) {
	}
	try {
		get_ground_diffuse(30, 700, .25, "unknown");
		return 4;
	}
	catch (const std::out_of_range&) {
	}
	return report(10, 295);
}
