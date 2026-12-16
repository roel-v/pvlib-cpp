#include <pvlib/weather.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) try {
    using namespace pvlib::iotools;
    int step = 0;
    auto require = [&](bool x) {
        ++step;
        if (!x)
            throw std::runtime_error("File mismatch at assertion " + std::to_string(step));
    };
    std::filesystem::path root = argc == 2 ? argv[1] : "";
#include "data/networks/cases.inc"
    return argc == 2 ? report(3, 35) : report(1, 2);
}

catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
