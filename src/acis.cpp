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
std::string quote(const std::string &x) {
    std::string s = "\"";
    for (unsigned char c : x) {
        if (c < 32)
            throw std::invalid_argument("ACIS field");
        if (c == '"' || c == '\\')
            s += '\\';
        s += char(c);
    }
    return s + '"';
}
Json post(const Transport &send, std::string endpoint, std::string body) {
    auto j = parse_json(fetch(send, {"https://data.rcc-acis.org/" + endpoint,
                                     {},
                                     {{"Content-Type", "application/json"}},
                                     "POST",
                                     body}));
    if (std::find(j.keys.begin(), j.keys.end(), "error") != j.keys.end())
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
    std::string body = "{\"sdate\":" + quote(start.substr(0, 10)) +
                       ",\"edate\":" + quote(end.substr(0, 10)) + ",\"output\":\"json\",";
    if (station)
        body += "\"sid\":" + quote(loc) +
                ",\"meta\":\"name,state,sids,sid_dates,ll,elev,uid,county,climdiv,valid_daterange,"
                "tzo,network\"";
    else
        body += "\"loc\":" + quote(loc) + ",\"grid\":" + quote(grid) +
                ",\"meta\":" + (mpe ? "[\"ll\"]" : "[\"ll\",\"elev\"]");
    body += ",\"elems\":[";
    for (auto &x : t.columns) {
        if (body.back() != '[')
            body += ',';
        body += "{\"name\":" + quote(x) + ",\"interval\":\"dly\",\"units\":" +
                quote(x == "pcpn"                  ? "mm"
                      : x == "snow" || x == "snwd" ? "cm"
                                                   : "degreeC") +
                "}";
    }
    auto j = post(send, station ? "StnData" : "GridData", body + "]}");
    auto &m = j.at("meta");
    for (auto k : m.keys) {
        auto &x = m.at(k);
        if (k == "ll") {
            t.meta[map ? "longitude" : "lon"] = x.items.at(0).value;
            t.meta[map ? "latitude" : "lat"] = x.items.at(1).value;
        } else if (k == "elev")
            t.meta[map ? "altitude" : "elev"] = number(x.value) * .3048;
        else if (!x.items.empty())
            t.nested_meta.children[k] = x.property();
        else
            t.meta[k] = x.value;
    }
    for (auto &data : j.at("data").items) {
        t.utc.push_back(timestamp(std::get<std::string>(data.items.at(0).value)));
        auto &row = t.rows.emplace_back();
        for (size_t i = 1; i <= t.columns.size(); ++i) {
            auto v = data.items.at(i).value;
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
    std::string body =
        "{\"bbox\":" +
        quote(decimal(lon[0]) + "," + decimal(lat[0]) + "," + decimal(lon[1]) + "," +
              decimal(lat[1])) +
        ",\"meta\":\"name,state,sids,sid_dates,ll,elev,uid,county,climdiv,tzo,network\"";
    if (!a.empty() && !b.empty())
        body += ",\"elems\":[\"maxt\",\"mint\",\"avgt\",\"obst\",\"pcpn\",\"snow\",\"snwd\"],"
                "\"sdate\":" +
                quote(a) + ",\"edate\":" + quote(b);
    auto j = post(send, "StnMeta", body + "}");
    auto list = j.at("meta");
    for (auto &x : list.items) {
        Json row;
        for (auto &key : x.keys)
            if (key != "ll" && key != "elev") {
                row.keys.push_back(key);
                row.items.push_back(x.at(key));
            }
        row.keys.insert(row.keys.end(), {"altitude", "longitude", "latitude"});
        row.items.push_back(x.at("elev"));
        row.items.push_back(x.at("ll").items.at(0));
        row.items.push_back(x.at("ll").items.at(1));
        x = std::move(row);
    }
    auto t = table(list);
    t.nested_meta = list.property();
    return t;
}
} // namespace pvlib::iotools
