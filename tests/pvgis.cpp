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
    {
        std::istringstream input(R"({"inputs":{"site":"\u2600"},"meta":{"inputs":{}},
            "outputs":{"hourly":[{"time":"20200101:0000","z":true,"a":null,"n":-2,"d":1.5}]}})");
        const auto data = read_pvgis_hourly(input, "json", false);
        require(data.columns == Strings{"z", "a", "n", "d"});
        const auto &row = data.rows.at(0);
        require(std::get<long long>(row.at(0)) == 1);
        require(std::holds_alternative<std::monostate>(row.at(1)));
        require(std::get<long long>(row.at(2)) == -2 && std::get<double>(row.at(3)) == 1.5);
        require(std::get<std::string>(data.nested_meta.at("inputs").at("site").value) ==
                "\xe2\x98\x80");
    }
    for (const std::string &bad : {std::string("{} trailing"), std::string(R"("\ud800")"),
                                   std::string(129, '[') + "0" + std::string(129, ']')}) {
        std::istringstream input(bad);
        try {
            read_pvgis_hourly(input, "json");
        } catch (const std::invalid_argument &) {
            continue;
        }
        throw std::runtime_error("Accepted malformed or over-nested JSON");
    }
    for (std::string stamp : {"2020010x:0000", "20200101:2561", "20200101:000x"}) {
        std::istringstream input(R"({"inputs":{},"meta":{"inputs":{}},
            "outputs":{"hourly":[{"time":")" + stamp + R"(","z":1}]}})");
        try {
            read_pvgis_hourly(input, "json");
            return 2;
        } catch (const std::invalid_argument &) {
        }
    }
#include "data/pvgis/cases.inc"
    return argc == 2 ? report(2, 34) : report(2, 4);
}
