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
#include "data/endpoints/cases.inc"

    return report(11, 14);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
