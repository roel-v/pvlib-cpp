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
#include "data/radiation/cases.inc"
    return argc == 2 ? report(2, 26) : report(2, 5);
}
