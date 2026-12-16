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
    Transport poll = [&](const Request &r) {
        if (r.method == "POST")
            return Response{200, R"({"WeatherRequestId":"abc"})"};
        return send(r);
    };
#include "data/commercial/cases.inc"

    return report(7, 15);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
