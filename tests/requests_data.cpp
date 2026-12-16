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
#include "data/requests_data/cases.inc"
    try {
        get_solcast_live([](auto &) { return Response{400, "bad request"}; }, 0, 0, "dummy");
        return 1;
    } catch (const ProviderError &e) {
        require(e.status == 400);
    }
    return report(5, 17);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
