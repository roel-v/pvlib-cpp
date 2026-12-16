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

    using namespace std::chrono_literals;
    Era5Polling poll;
    Era5Polling::Clock::time_point now{};
    poll.budget = 1500ms;
    poll.now = [&] { return now; };
    poll.wait = [&](auto delay) { now += delay; };
    int calls = 0;
    std::string state;
    Transport delayed = [&](const Request &r) {
        if (r.url.ends_with("/jobs/test")) {
            ++calls;
            require(r.timeout == (calls == 1 ? 1.5 : .25));
            now += state == "late" ? 1600ms : (state == "retry" && calls == 2 ? 200ms : 250ms);
            if (state == "failed")
                return Response{200, R"({"status":"failed"})"};
            if (state == "pending" || (state == "retry" && calls == 1))
                return Response{200, R"({"status":"running"})"};
        }
        return era(r);
    };
    auto run = [&] {
        return get_era5_with_polling(delayed, 40, -80, "2020-06-01", "2020-06-01",
                                     {"temp_air"}, "dummy", poll);
    };
    for (auto scenario : {"failed", "late", "pending"}) {
        state = scenario;
        calls = 0;
        try {
            run();
            return 2;
        } catch (const std::runtime_error &error) {
            require(std::string(error.what()).starts_with("ERA5"));
        }
        require(calls == (state == "pending" ? 2 : 1));
    }
    // Leave room for a successful retry after the first request and wait.
    state = "retry";
    calls = 0;
    response = "valid_time,t2m\n2020-06-01 15:00:00,298.15\n";
    require(run().rows.size() == 1 && calls == 2);
    return report(2, 7);
} catch (const std::exception &e) {
    std::cerr << e.what();
    return 1;
}
