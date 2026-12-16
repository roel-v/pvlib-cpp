#include <pvlib/irradiance.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::irradiance;
#include "data/split/cases.inc"
	try {
		erbs_driesse(100, 20);
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		complete_irradiance(10, 1, 2, 3);
		return 3;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		complete_irradiance(10);
		return 4;
	}
	catch (const std::invalid_argument&) {
	}
	return report(22, 331);
}
