#include <pvlib/location.hpp>
#include <pvlib/weather.hpp>
#include "scalar_check.hpp"
#include <fstream>
int main(int argc, char **argv) {
    using namespace pvlib::location;
    pvlib::iotools::Weather t;
    t.meta = {{"latitude", 52.},
              {"longitude", 5.},
              {"TZ", 1.},
              {"altitude", 2.},
              {"city", std::string("A")}};
    auto site = Location::from_epw(t);
    if (site.name != "A" || site.tz().name() != "Etc/GMT-1")
        return 1;
#include "data/sites/cases.inc"
    return argc == 2 ? report(15, 164) : report(14, 160);
}
