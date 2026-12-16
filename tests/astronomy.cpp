#include <pvlib/astronomy.hpp>
#include "scalar_check.hpp"
#include <iomanip>
#include <vector>
int main(int argc, char **) {
    using namespace pvlib::solarposition;
    bool live = argc == 2;
    std::vector<double> raw;
    size_t cursor = 0;
    Observer site{32.2, -111, 700};
    EphemEngine engine = [&](auto &o, double d, std::string attr) {
        if (!live)
            return raw.at(cursor++);
        std::cout << "query " << std::setprecision(17) << o.latitude << " " << o.longitude << " "
                  << o.altitude << " " << o.pressure << " " << o.temperature << " " << o.horizon
                  << " " << d << " " << attr << std::endl;
        double x;
        if (!(std::cin >> x))
            throw std::runtime_error("engine reply");
        return x;
    };
#include "data/astronomy/cases.inc"
    auto root =
        calc_time([](auto &, double d, auto) { return d - 25567.5; }, -100, 100, site, "alt", 0);
    if (std::abs(root) > 2e-6)
        return 1;
    auto c = spa_c(
        [](auto &args) {
            if (args.at("pressure") != 1013.25 || args.at("hour") != 0)
                throw std::runtime_error("SPA input");
            return Raw{{"time_zone", 0}, {"azimuth", 90}, {"zenith", 81}, {"e", 9}, {"e0", 8}};
        },
        0, site);
    if (c.at("zenith") != 82 || c.at("apparent_elevation") != 9)
        return 1;
    return report(10, 26);
}
