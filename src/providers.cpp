// pvlib 0.16.1 iotools/solcast.py and sodapro.py (LICENSE.pvlib)
#include "provider_internal.hpp"
#include <charconv>
#include <algorithm>
namespace pvlib::iotools {
namespace service {
std::string fetch(const Transport &send, const Request &r) {
    auto response = send(r);
    if (response.status < 200 || response.status >= 300)
        throw ProviderError(response.status);
    return response.body;
}
std::string decimal(double x) {
    char buf[64];
    auto result = std::to_chars(buf, buf + sizeof(buf), x);
    if (result.ec != std::errc{})
        throw std::invalid_argument("Number out of range");
    return std::string(buf, result.ptr);
}
std::int64_t timestamp(const std::string &s) {
    auto date = epoch(std::stoi(s.substr(0, 4)), std::stoi(s.substr(5, 2)),
                      std::stoi(s.substr(8, 2)), s.size() >= 16 ? std::stoi(s.substr(11, 2)) : 0,
                      s.size() >= 16 ? std::stoi(s.substr(14, 2)) : 0,
                      s.size() >= 19 ? std::stoi(s.substr(17, 2)) : 0);
    auto pos = s.find_first_of("+-", 10);
    if (pos != s.npos) {
        int h = std::stoi(s.substr(pos + 1, 2)), m = std::stoi(s.substr(pos + 4, 2));
        date -= (s[pos] == '+' ? 1 : -1) * (h * 3600 + m * 60);
    }
    return date;
}
void apply_mapping(Weather &t, const std::vector<ParameterMap> &mappings) {
    for (auto &m : mappings) {
        auto p = std::find(t.columns.begin(), t.columns.end(), m.source);
        if (p == t.columns.end())
            continue;
        *p = m.pvlib_name;
        for (auto &row : t.rows) {
            auto &x = row.at(p - t.columns.begin());
            if (x.index() == 1 || x.index() == 2)
                x = m.conversion(number(x));
        }
    }
}
Weather table(const Json &items) {
    Weather t;
    for (const auto &item : items) {
        for (const auto &[k, value] : item.items())
            if (std::find(t.columns.begin(), t.columns.end(), k) == t.columns.end())
                t.columns.push_back(k);
    }
    for (const auto &item : items) {
        auto &row = t.rows.emplace_back(t.columns.size());
        for (const auto &[k, value] : item.items())
            row.at(t.index(k)) = json_value(value);
    }
    return t;
}
} // namespace service
using namespace service;
namespace {
int duration(const std::string &s) {
    int seconds = 0, value = 0;
    for (char c : s) {
        if (c == 'P' || c == 'T')
            continue;
        if (c >= '0' && c <= '9') {
            if (value > 86400)
                throw std::invalid_argument("Duration");
            value = value * 10 + c - '0';
            continue;
        }
        if (value > 86400 || seconds > 86400)
            throw std::invalid_argument("Duration");
        if (c == 'H')
            seconds += value * 3600;
        else if (c == 'M')
            seconds += value * 60;
        else if (c == 'S')
            seconds += value;
        else
            throw std::invalid_argument("Period");
        value = 0;
    }
    return seconds;
}
Weather solcast_request(const Transport &send, double lat, double lon, const std::string &key,
                        bool map, Parameters args, const std::string &kind) {
    args["latitude"] = decimal(lat);
    args["longitude"] = decimal(lon);
    args["format"] = "json";
    if (kind == "historic") {
        if (!args.count("start"))
            throw std::invalid_argument("Missing historic start");
        args["api_key"] = key;
    }
    Request r{"https://api.solcast.com.au/data/" + kind + "/radiation_and_weather",
              args,
              {{"Authorization", "Bearer " + key}}};
    auto json = parse_json(fetch(send, r));
    if (!json.is_object() || json.empty())
        throw std::invalid_argument("Missing Solcast data");
    const auto &items = *json.begin();
    auto t = table(items);
    t.meta = {{"latitude", lat}, {"longitude", lon}};
    if (map) {
        for (const auto &x : items)
            t.utc.push_back(timestamp(x.at("period_end").get<std::string>()) -
                            duration(x.at("period").get<std::string>()) / 2);
        for (auto k : {"period_end", "period"}) {
            auto i = t.index(k);
            t.columns.erase(t.columns.begin() + i);
            for (auto &row : t.rows)
                row.erase(row.begin() + i);
        }
        apply_mapping(t, solcast::variable_map());
    }
    return t;
}
} // namespace
Weather get_solcast_live(const Transport &send, double lat, double lon, const std::string &key,
                         bool map, Parameters args) {
    return solcast_request(send, lat, lon, key, map, args, "live");
}
Weather get_solcast_forecast(const Transport &send, double lat, double lon, const std::string &key,
                             bool map, Parameters args) {
    return solcast_request(send, lat, lon, key, map, args, "forecast");
}
Weather get_solcast_historic(const Transport &send, double lat, double lon, const std::string &key,
                             bool map, Parameters args) {
    return solcast_request(send, lat, lon, key, map, args, "historic");
}
Weather get_solcast_tmy(const Transport &send, double lat, double lon, const std::string &key,
                        bool map, Parameters args) {
    return solcast_request(send, lat, lon, key, map, args, "tmy");
}
Weather get_cams(const Transport &send, double lat, double lon, std::string start, std::string end,
                 std::string email, std::string id, double altitude, std::string step,
                 std::string ref, bool verbose, bool integrated, std::string label, bool map,
                 double timeout) {
    static const Parameters periods{
        {"1min", "PT01M"}, {"15min", "PT15M"}, {"1h", "PT01H"}, {"1d", "P01D"}, {"1M", "P01M"}};
    if (id != "mcclear" && id != "cams_radiation")
        throw std::invalid_argument("CAMS identifier");
    if (auto i = email.find('@'); i != email.npos)
        email.replace(i, 1, "%2540");
    Request r;
    r.url = "https://api.soda-solardata.com/service/wps?DataInputs=latitude=" + decimal(lat) +
            ";longitude=" + decimal(lon) + ";altitude=" + decimal(altitude) +
            ";date_begin=" + start.substr(0, 10) + ";date_end=" + end.substr(0, 10) +
            ";time_ref=" + ref + ";summarization=" + periods.at(step) + ";username=" + email +
            ";verbose=" + (verbose && step == "1min" && ref == "UT" ? "true" : "false");
    r.params = {{"Service", "WPS"},
                {"Request", "Execute"},
                {"Identifier", "get_" + id},
                {"version", "1.0.0"},
                {"RawDataOutput", "irradiation"}};
    r.timeout = timeout;
    std::istringstream input(fetch(send, r));
    return read_cams(input, integrated, label, map);
}
} // namespace pvlib::iotools
