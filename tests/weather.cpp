#include <pvlib/weather.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) try {
    using namespace pvlib::iotools;
    auto require = [](bool x) {
        if (!x)
            throw std::runtime_error("File mismatch");
    };
    std::filesystem::path root = argc == 2 ? argv[1] : "";
    {
        std::istringstream input("LOCATION,Site,State,NL,X,01234,52.1,4.1,0,4\n"
                                 "header\nheader\nheader\nheader\nheader\nheader\nheader\n"
                                 "9999,12,31,24,60,info\n");
        if (read_epw(input, 9999).utc.at(0) != 253402297200LL)
            throw std::runtime_error("EPW year 9999 timestamp");
    }
#include "data/weather/cases.inc"
    return argc == 2 ? report(3, 33) : report(2, 9);
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
