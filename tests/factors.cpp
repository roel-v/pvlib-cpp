#include <pvlib/bifacial.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    using namespace pvlib::bifacial;
    std::vector<Sample> data = {{"2017-08-31T11:00", 110, 20, 90, 10, 1000, 50, .2},
                                {"2017-08-31T12:00", 140, 10, 90, 0, 300, 500, .2}};
    auto engine = [&](const std::string &request) {
        if (argc == 3) {
            if (std::string(argv[1]) == "--emit")
                std::ofstream(argv[2]) << request;
            else {
                std::ifstream file(argv[2]);
                if (!file)
                    throw std::runtime_error("No engine output");
                else {
                    std::ostringstream s;
                    s << file.rdbuf();
                    return s.str();
                }
            }
        }
        if (request.find("2017-08-31T11:00 1000 50 20 110 10 90") == std::string::npos)
            throw std::runtime_error("engine request order");
        return std::string("100 20 97 19\n200 40 194 38\n");
    };
    auto result = pvfactors_timeseries(data, {0, .4, 1.75, 2.44}, engine);
    if (argc == 3 && std::string(argv[1]) == "--verify") {
#include "data/factors/cases.inc"
        return report(4, 8);
    }
    if (result.size() != 2 || result[0].absorbed_front != 97 || result[1].back != 40)
        return 2;
    try {
        pvfactors_timeseries(data, {0, .4, 1.75, 2.44}, [](auto &) { return ""; });
        return 3;
    } catch (const std::runtime_error &) {
    }
    return 0;
}
