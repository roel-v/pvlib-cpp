// pvlib-python 0.16.1 iotools (LICENSE.pvlib)
#include "provider_internal.hpp"
#include <algorithm>
#include <cmath>
namespace pvlib::iotools {
using namespace service;

namespace {
const Mapping names{{"pcpn", "precipitation"},
                    {"maxt", "temp_air_max"},
                    {"avgt", "temp_air_average"},
                    {"obst", "temp_air_observation"},
                    {"mint", "temp_air_min"},
                    {"cdd", "cooling_degree_days"},
                    {"hdd", "heating_degree_days"},
                    {"gdd", "growing_degree_days"},
                    {"snow", "snowfall"},
                    {"snwd", "snowdepth"},
                    {"lat", "latitude"},
                    {"lon", "longitude"},
                    {"elev", "altitude"}};
std::string field(std::string value) {
    if (std::any_of(value.begin(), value.end(), [](unsigned char c) { return c < 32; }))
        throw std::invalid_argument("ACIS field");
    return value;
}
Json post(const Transport &send, std::string endpoint, const Json &body) {
    auto j = parse_json(fetch(send, {"https://data.rcc-acis.org/" + endpoint,
                                     {},
                                     {{"Content-Type", "application/json"}},
                                     "POST",
                                     body.dump()}));
    if (j.contains("error"))
        throw std::runtime_error("ACIS error response");
    return j;
}
Weather daily(const Transport &send, std::string loc, std::string start, std::string end,
              std::string grid, bool map, bool mpe = false, double trace = .001) {
    bool station = grid.empty();
    Weather t;
    t.columns = station ? Strings{"maxt", "mint", "avgt", "obst", "pcpn",
                                  "snow", "snwd", "cdd",  "hdd",  "gdd"}
                : mpe   ? Strings{"pcpn"}
                        : Strings{"pcpn", "maxt", "mint", "avgt", "cdd", "hdd", "gdd"};
    Json body = {{"sdate", field(start.substr(0, 10))}, {"edate", field(end.substr(0, 10))},
                 {"output", "json"}};
    if (station) {
        body["sid"] = field(loc);
        body["meta"] = "name,state,sids,sid_dates,ll,elev,uid,county,climdiv,valid_daterange,"
                       "tzo,network";
    } else {
        body["loc"] = field(loc);
        body["grid"] = field(grid);
        body["meta"] = mpe ? Strings{"ll"} : Strings{"ll", "elev"};
    }
    for (const auto &x : t.columns) {
        const auto units = x == "pcpn" ? "mm" : x == "snow" || x == "snwd" ? "cm" : "degreeC";
        body["elems"].push_back({{"name", x}, {"interval", "dly"}, {"units", units}});
    }
    auto j = post(send, station ? "StnData" : "GridData", body);
    for (const auto &[k, x] : j.at("meta").items()) {
        if (k == "ll") {
            t.meta[map ? "longitude" : "lon"] = json_value(x.at(0));
            t.meta[map ? "latitude" : "lat"] = json_value(x.at(1));
        } else if (k == "elev")
            t.meta[map ? "altitude" : "elev"] = number(json_value(x)) * .3048;
        else if (x.is_structured() && !x.empty())
            t.nested_meta.children[k] = json_property(x);
        else
            t.meta[k] = json_value(x);
    }
    for (const auto &data : j.at("data")) {
        t.utc.push_back(timestamp(data.at(0).get<std::string>()));
        auto &row = t.rows.emplace_back();
        for (size_t i = 1; i <= t.columns.size(); ++i) {
            auto v = json_value(data.at(i));
            if (auto s = std::get_if<std::string>(&v)) {
                if (*s == "M")
                    v = std::monostate{};
                else if (*s == "T")
                    v = trace;
                else
                    v = scalar(*s);
            }
            if (!station && v.index() && number(v) == -999)
                v = std::monostate{};
            row.push_back(v);
        }
    }
    if (map)
        rename(t, names);
    return t;
}
} // namespace
Weather get_acis_prism(const Transport &send, double lat, double lon, std::string a, std::string b,
                       bool map) {
    return daily(send, decimal(lon) + "," + decimal(lat), a, b, "21", map);
}
Weather get_acis_nrcc(const Transport &send, double lat, double lon, std::string a, std::string b,
                      std::string grid, bool map) {
    return daily(send, decimal(lon) + "," + decimal(lat), a, b, grid, map);
}
Weather get_acis_mpe(const Transport &send, double lat, double lon, std::string a, std::string b,
                     bool map) {
    return daily(send, decimal(lon) + "," + decimal(lat), a, b, "2", map, true);
}
Weather get_acis_station_data(const Transport &send, std::string id, std::string a, std::string b,
                              double trace, bool map) {
    return daily(send, id, a, b, "", map, false, trace);
}
Weather get_acis_available_stations(const Transport &send, std::array<double, 2> lat,
                                    std::array<double, 2> lon, std::string a, std::string b) {
    Json body = {{"bbox", decimal(lon[0]) + "," + decimal(lat[0]) + "," + decimal(lon[1]) +
                             "," + decimal(lat[1])},
                 {"meta", "name,state,sids,sid_dates,ll,elev,uid,county,climdiv,tzo,network"}};
    if (!a.empty() && !b.empty()) {
        body["elems"] = Strings{"maxt", "mint", "avgt", "obst", "pcpn", "snow", "snwd"};
        body["sdate"] = field(a);
        body["edate"] = field(b);
    }
    auto j = post(send, "StnMeta", body);
    auto &list = j.at("meta");
    for (auto &x : list) {
        Json row = Json::object();
        for (const auto &[key, value] : x.items())
            if (key != "ll" && key != "elev")
                row[key] = value;
        row["altitude"] = x.at("elev");
        row["longitude"] = x.at("ll").at(0);
        row["latitude"] = x.at("ll").at(1);
        x = std::move(row);
    }
    auto t = table(list);
    t.nested_meta = json_property(list);
    return t;
}
} // namespace pvlib::iotools
