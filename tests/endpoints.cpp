#include <pvlib/providers.hpp>
#include "scalar_check.hpp"
int main() try {
    using namespace pvlib::iotools;
    Request last;
    std::string response;
    Transport send = [&](const Request &request) {
        last = request;
        return Response{200, response};
    };
    auto require = [](bool x) {
        if (!x)
            throw std::runtime_error("Provider contract");
    };
    PsmOptions options;
    options.parameters = {"temp_air", "pressure", "ghi"};
    response = R"({"meta":{},"outputs":{"horizon_profile":[{"H_hor":7,"A":-180}]}})";
    const auto horizon = get_pvgis_horizon(send, 45, 8);
    require(horizon.numeric(0, "horizon_azimuth") == 0);
    require(horizon.numeric(0, "horizon_elevation") == 7);
#include "data/endpoints/cases.inc"

    return report(11, 14);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
