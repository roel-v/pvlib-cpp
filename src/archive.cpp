#include <pvlib/dates.hpp>
// pvlib-python 0.16.1 iotools (LICENSE.pvlib)
#include "provider_internal.hpp"
#include <algorithm>
#include <cmath>
namespace pvlib::iotools {
using namespace service;
Weather empty_bsrn(const Strings &);

namespace {
std::string padded(int x, int n) {
    auto s = std::to_string(x);
    if (s.size() < size_t(n))
        s.insert(0, n - s.size(), '0');
    return s;
}
Weather archive(const Transport &send, int kind, std::string station, std::string start,
                std::string end, std::string type, bool map, Strings records) {
    static const std::string bases[] = {"https://gml.noaa.gov/aftp/data/radiation/solrad/",
                                        "https://gml.noaa.gov/aftp/data/radiation/surfrad/",
                                        "http://solardata.uoregon.edu/download/Archive/",
                                        "ftp://ftp.bsrn.awi.de/"};
    if (kind != 2)
        for (char &c : station)
            if (c >= 'A' && c <= 'Z')
                c += 'a' - 'A';
    Weather all;
    Strings files, missing;
    auto first = timestamp(start.substr(0, 10)), last = timestamp(end.substr(0, 10));
    if (kind >= 2)
        first = timestamp(start.substr(0, 7) + "-01");
    for (auto s = first; s <= last; s += 86400) {
        auto date = tools::TimeZone{}.local(double(s));
        if (kind >= 2 && date.day != 1)
            continue;
        auto y = padded(date.year % 100, 2), m = padded(date.month, 2);
        std::string file = kind == 3   ? station + m + y + ".dat.gz"
                           : kind == 2 ? station + type + y + m + ".txt"
                                       : station + "/" + std::to_string(date.year) + "/" + station +
                                             y + padded(tools::day_of_year(date), 3) + ".dat";
        files.push_back(file);
        auto res = send({bases[kind] + (kind == 3 ? station + "/" : "") + file});
        if (res.status >= 400) {
            if (kind == 3 && res.status != 404 && res.status != 550)
                throw ProviderError(res.status);
            missing.push_back(file);
            continue;
        }
        std::istringstream input(res.body);
        auto t = kind == 3   ? read_bsrn(input, records)
                 : kind == 2 ? read_srml(input, map)
                 : kind == 1 ? read_surfrad(input, true)
                             : read_solrad(input, station == "msn");
        if (all.columns.empty())
            all.columns = t.columns;
        if (all.columns != t.columns)
            throw std::invalid_argument("Archive columns changed");
        all.meta = std::move(t.meta);
        all.offset_seconds = t.offset_seconds;
        all.utc.insert(all.utc.end(), t.utc.begin(), t.utc.end());
        for (auto &row : t.rows)
            all.rows.push_back(std::move(row));
    }
    if (kind == 3) {
        if (all.columns.empty())
            return empty_bsrn(records);
        return all;
    }
    if (files.size() == missing.size())
        throw std::invalid_argument("No available files");
    all.meta["filenames"] = files;
    all.meta["station"] = station;
    if (kind == 2)
        all.meta["filetype"] = type;
    return all;
}
} // namespace
Weather get_solrad(const Transport &send, std::string station, std::string start, std::string end) {
    return archive(send, 0, station, start, end, "", true, {});
}
Weather get_surfrad(const Transport &send, std::string station, std::string start, std::string end,
                    bool map) {
    return archive(send, 1, station, start, end, "", true, {});
}
Weather get_srml(const Transport &send, std::string station, std::string start, std::string end,
                 std::string type, bool map) {
    return archive(send, 2, station, start, end, type, map, {});
}
Weather get_bsrn(const Transport &send, std::string station, std::string start, std::string end,
                 Strings records) {
    return archive(send, 3, station, start, end, "", true, records);
}
Weather get_nasa_power(const Transport &send, double lat, double lon, std::string start,
                       std::string end, Strings variables, bool map, Parameters options) {
    static const Mapping names{{"ALLSKY_SFC_SW_DWN", "ghi"},
                               {"ALLSKY_SFC_SW_DIFF", "dhi"},
                               {"ALLSKY_SFC_SW_DNI", "dni"},
                               {"ALLSKY_SRF_ALB", "albedo"},
                               {"ALLSKY_SFC_LW_DWN", "longwave_down"},
                               {"CLRSKY_SFC_SW_DIFF", "dhi_clear"},
                               {"CLRSKY_SFC_SW_DNI", "dni_clear"},
                               {"CLRSKY_SFC_SW_DWN", "ghi_clear"},
                               {"PS", "pressure"},
                               {"RH2M", "relative_humidity"},
                               {"T2M", "temp_air"},
                               {"T2MDEW", "temp_dew"},
                               {"TQV", "precipitable_water"},
                               {"TOA_SW_DWN", "ghi_extra"},
                               {"WS2M", "wind_speed_2m"},
                               {"WS10M", "wind_speed"}};
    std::string vars;
    for (auto name : variables) {
        for (auto &[a, b] : names)
            if (name == b) {
                name = a;
                break;
            }
        if (!vars.empty())
            vars += ',';
        vars += name;
    }
    auto date = [](std::string s) { return s.substr(0, 4) + s.substr(5, 2) + s.substr(8, 2); };
    options.insert({{"latitude", decimal(lat)},
                    {"longitude", decimal(lon)},
                    {"start", date(start)},
                    {"end", date(end)},
                    {"community", "re"},
                    {"parameters", vars},
                    {"format", "json"},
                    {"header", "True"},
                    {"time-standard", "utc"}});
    auto j =
        parse_json(fetch(send, {"https://power.larc.nasa.gov/api/temporal/hourly/point", options}));
    Weather t;
    auto &coords = j.at("geometry").at("coordinates").items;
    auto &data = j.at("properties").at("parameter");
    for (auto &key : j.at("header").keys)
        t.meta[key] = j.at("header").at(key).value;
    for (auto key : {"times", "parameters"})
        t.nested_meta.children[key] = j.at(key).property();
    t.meta["longitude"] = coords.at(0).value;
    t.meta["latitude"] = coords.at(1).value;
    t.meta["altitude"] = coords.at(2).value;
    double fill = number(t.meta.at("fill_value"));
    t.columns = data.keys;
    if (map)
        rename(t, names);
    std::map<std::string, size_t> indices;
    for (size_t i = 0; i < data.items.size(); ++i) {
        auto &col = data.items[i];
        for (size_t k = 0; k < col.keys.size(); ++k) {
            auto &x = col.keys[k];
            if (!indices.count(x)) {
                indices[x] = t.rows.size();
                t.rows.emplace_back(t.columns.size());
                t.utc.push_back(epoch(std::stoi(x.substr(0, 4)), std::stoi(x.substr(4, 2)),
                                      std::stoi(x.substr(6, 2)), std::stoi(x.substr(8, 2))));
            }
            auto &v = col.items[k].value;
            if (!v.index() || number(v) == fill)
                continue;
            t.rows[indices.at(x)][i] = number(v) * (t.columns[i] == "pressure"             ? 1000
                                                    : t.columns[i] == "precipitable_water" ? .1
                                                                                           : 1);
        }
    }
    return t;
}
} // namespace pvlib::iotools
