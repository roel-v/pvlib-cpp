#include <pvlib/bifacial.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::bifacial;
#include "data/sheds/cases.inc"
	try {
		infinite_sheds::get_irradiance_poa(30, 180, 60, 175, .5, 1, 2, 700, 200, 1000, .2, "haydavies");
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	return report(15, 658);
}
