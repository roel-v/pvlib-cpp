#include <pvlib/irradiance.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::irradiance;
#include "data/inverse/cases.inc"
	try {
		ghi_from_poa_driesse_2024(30, 180, 45, 135, 300, 1366, {}, .25, -1e-6);
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		gti_dirint({ { 20140624, 175, 20, 100, 80, 90 } }, 30, 180);
		return 3;
	}
	catch (const std::invalid_argument&) {
	}
	return report(8, 306);
}
