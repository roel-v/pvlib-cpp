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
    Strings recorded;
    Transport absent = [&](auto &r) {
        recorded.push_back(r.url);
        return Response{404, ""};
    };
    auto empty = get_bsrn(absent, "PAY", "2024-02-28", "2024-03-01");
    require(empty.rows.empty() && recorded.at(1) == "ftp://ftp.bsrn.awi.de/pay/pay0324.dat.gz");
#include "data/archive/cases.inc"

    return report(1, 6);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
