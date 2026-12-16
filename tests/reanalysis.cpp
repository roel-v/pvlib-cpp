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
    std::string other;
    Transport era = [&](auto &r) {
        if (r.method == "POST") {
            require(r.body.find("2m_temperature") != std::string::npos);
            return Response{200, R"({"jobID":"test","metadata":{}})"};
        }
        if (r.url.find("/results") != std::string::npos)
            return Response{200, R"({"asset":{"value":{"href":"https://example.invalid/data"}}})"};
        if (r.url.find("/jobs/") != std::string::npos)
            return Response{200, R"({"status":"successful"})"};
        require(r.headers.empty());
        return send(r);
    };
    Transport merra = [&](auto &r) {
        last = r;
        return Response{200, r.params.at("data") == "M2T1NXRAD_5_12_4_T2M" ? other : response};
    };
#include "data/reanalysis/cases.inc"

    return report(2, 7);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
