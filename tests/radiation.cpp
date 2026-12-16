#include <pvlib/weather.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    using namespace pvlib::iotools;
    auto require = [](bool x) {
        if (!x)
            throw std::runtime_error("File mismatch");
    };
    std::filesystem::path root = argc == 2 ? argv[1] : "";
    auto sample = [](std::string value, std::string stamp) {
        std::istringstream input("# Latitude: " + value +
            "\n# Summarization (integration) period: 0 year 1 month 0 day 0 h 0 min 0 s"
            "\n# Observation period;GHI\n" + stamp + "/2020-04-01T00:00:00.0;100\n");
        return read_cams(input, false, "left");
    };
    auto leap = sample(" +12.5 ", "2020-02-29T24:00:00.0");
    require(number(leap.meta.at("latitude")) == 12.5);
    require(leap.utc == sample("12", "2020-03-01T01:00+01:00").utc);
    for (auto bad : {"12oops", "12,5", "+-12", ""}) {
        try {
            sample(bad, "2020-03-01");
            return 2;
        } catch (const std::invalid_argument &) {
        }
    }
    for (auto bad : {"2021-02-29", "2020-03-0x", "2020-03-01T24:01", "2020-03-01T12:00+01:60"}) {
        try {
            sample("12", bad);
            return 3;
        } catch (const std::invalid_argument &) {
        }
    }
#include "data/radiation/cases.inc"
    return argc == 2 ? report(2, 26) : report(2, 5);
}
