#include <pvlib/mapping.hpp>
#include <pvlib/weather.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    using namespace pvlib::iotools;
#include "data/mapping/cases.inc"
    for (auto input : {"", "{", "[1,]", "null false", "[01]"}) {
        std::istringstream bad(input);
        try {
            read_pvgis_tmy(bad, "json");
            return 1;
        } catch (const std::invalid_argument &) {
        }
    }
    if (argc == 2) {
        std::ifstream input(argv[1]);
        auto t = read_bsrn(input, {"0300", "0500"});
        if (t.rows.size() != 43200 || t.columns.size() != 32 ||
            t.utc.back() - t.utc.front() != 43199 * 60 || t.index("uvb_reflected_std") >= 32)
            return 1;
    }
    return report(2, 132);
}
