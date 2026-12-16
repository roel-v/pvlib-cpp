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
    if (live) {
        Observer golden{39.742476, -105.1786};
        auto center = sun_rise_set_transit_ephem(engine, 1451804400., golden);
        golden.horizon = "-0:34";
        auto edge = sun_rise_set_transit_ephem(engine, 1451804400., golden);
        if (std::round((edge.sunrise - center.sunrise) / 60) != -4)
            return 1;
        double au = pyephem_earthsun_distance(engine, 1414368000.);
        if (!(std::abs(1366.1 / (au * au) - 1383.636203) < 10))
            return 1;
    }
    for (double tol : {0., 1., NAN * 1.}) {
        try {
            calc_time([](auto &, double, auto) -> double { throw std::runtime_error("callback"); },
                      0, tol == 1 ? -1 : 1, site, "alt", 0, tol);
            return 2;
        } catch (const std::invalid_argument &) {
        }
    }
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
