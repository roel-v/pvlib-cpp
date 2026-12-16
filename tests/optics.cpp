#include <pvlib/iam.hpp>
#include "scalar_check.hpp"

int main()
{
	using namespace pvlib::iam;
	auto marion_integrate = [](double tilt, std::string_view region, int n) {
		return pvlib::iam::marion_integrate([](double a) { return ashrae(a); }, tilt, region, n);
	};
#include "data/optics/cases.inc"
	try {
		interp(1, { 0, 20 }, { 1, .8 }, "cubic");
		return 2;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		interp(1, { 0, 20 }, { 1, -.8 });
		return 3;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		marion_integrate(20, "bad", 180);
		return 4;
	}
	catch (const std::invalid_argument&) {
	}
	try {
		marion_diffuse("bad", 20);
		return 5;
	}
	catch (const std::invalid_argument&) {
	}
	return report(5, 210);
}
