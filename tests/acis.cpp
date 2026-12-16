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
    response = R"({"meta":{},"data":[]})";
    get_acis_station_data(send, "a\"b\\c", "2020-01-01", "2020-01-02");
    require(last.body.find(R"("sid":"a\"b\\c")") != std::string::npos);
#include "data/acis/cases.inc"

    return report(6, 32);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
