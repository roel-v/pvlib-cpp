#include <pvlib/pvarray.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::pvarray;
#include "data/adr/cases.inc"
	try {
		fit_pvefficiency_adr({ 1 }, { 2 }, {});
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	return report(6, 91);
}
