// Test-only adapter for pvlib-python 0.16.1 public weather fixtures.
#include <pvlib/weather.hpp>
#include <pvlib/location.hpp>
#include <fstream>
#include <pvlib/providers.hpp>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
using namespace pvlib::iotools;
Weather read(std::istream &in, std::string name, bool map, std::string option) {
    if (name == "read_epw")
        return read_epw(in, option.empty() ? std::optional<int>{} : std::stoi(option));
    if (name == "read_tmy3")
        return read_tmy3(in, option.empty() ? std::optional<int>{} : std::stoi(option), map);
    if (name == "read_tmy2")
        return read_tmy2(in);
    if (name == "read_nsrdb_psm4")
        return read_nsrdb_psm4(in, map);
    if (name == "read_srml")
        return read_srml(in, map);
    if (name == "read_midc" && option == "short") {
        std::ostringstream text;
        text << in.rdbuf();
        return read_midc_raw_data_from_nrel([&](auto &) { return Response{200, text.str()}; }, "",
                                            "2019-11-15", "2019-11-15");
    }
    if (name == "read_midc")
        return read_midc(in,
                         option == "rename"
                             ? std::map<std::string, std::string>{{"Global PSP [W/m^2]", "ghi"}}
                             : std::map<std::string, std::string>{},
                         option == "raw");
    if (name == "read_solaranywhere")
        return read_solaranywhere(in, map);
    if (name == "read_crn")
        return read_crn(in, map);
    if (name == "read_solrad")
        return read_solrad(in, option == "msn");
    if (name == "read_surfrad")
        return read_surfrad(in, map);
    if (name == "read_bsrn")
        return read_bsrn(in, option == "uv"       ? Strings{"0300", "0500"}
                             : option == "absent" ? Strings{"0500"}
                                                  : Strings{"0100"});
    if (name == "read_cams")
        return read_cams(in, option == "integrated", option == "integrated" ? "left" : "", map);
    if (name == "read_pvgis_hourly")
        return read_pvgis_hourly(in, option, map);
    if (name == "read_pvgis_tmy")
        return read_pvgis_tmy(in, option, map);
    throw std::invalid_argument(name);
}
int main(int argc, char **argv) {
    if (argc != 5)
        return 2;
    try {
        std::ifstream input(argv[1]);
        if (!input)
            throw std::runtime_error("missing fixture");
        auto w = read(input, argv[2], std::string(argv[3]) == "1", argv[4]);
        std::string path = argv[1];
        if (path.find("NLD_Amsterdam062400_IWEC.epw") != path.npos ||
            path.find("12839.tm2") != path.npos || path.find("703165TY.csv") != path.npos) {
            using pvlib::location::Location;
            auto site =
                std::string(argv[2]) == "read_epw" ? Location::from_epw(w) : Location::from_tmy(w);
            if (site.name.empty() || site.altitude == 0 || site.tz().name() == "UTC")
                return 6;
        }
        if (w.rows.size() != w.utc.size())
            return 3;
        std::cout << std::setprecision(17) << "utc";
        for (auto &c : w.columns)
            std::cout << '\t' << c;
        std::cout << '\n';
        for (size_t i = 0; i < w.rows.size(); ++i) {
            if (w.rows[i].size() != w.columns.size())
                return 4;
            std::cout << w.utc[i];
            for (auto &v : w.rows[i]) {
                std::cout << '\t';
                if (auto p = std::get_if<long long>(&v))
                    std::cout << *p;
                else if (auto p = std::get_if<double>(&v))
                    std::cout << *p;
                else if (auto p = std::get_if<std::string>(&v))
                    std::cout << *p;
            }
            std::cout << '\n';
        }
    } catch (const std::exception &e) {
        std::cerr << e.what();
        return 5;
    }
}
