// pvlib 0.16.1 iotools/pvgis.py (LICENSE.pvlib)
#include "weather_internal.hpp"
#include "json.hpp"
#include <sstream>
namespace pvlib::iotools {
using namespace records;
namespace {
const Mapping names{{"G(h)", "ghi"},
                    {"Gb(n)", "dni"},
                    {"Gd(h)", "dhi"},
                    {"G(i)", "poa_global"},
                    {"Gb(i)", "poa_direct"},
                    {"Gd(i)", "poa_sky_diffuse"},
                    {"Gr(i)", "poa_ground_diffuse"},
                    {"H_sun", "solar_elevation"},
                    {"T2m", "temp_air"},
                    {"RH", "relative_humidity"},
                    {"SP", "pressure"},
                    {"WS10m", "wind_speed"},
                    {"WD10m", "wind_direction"}};
std::int64_t timestamp(const std::string &x) {
    if (x.size() != 13 || x[8] != ':')
        throw std::invalid_argument("PVGIS timestamp");
    int h = digits(x, 9, 2), m = digits(x, 11, 2);
    if (h > 23 || m > 59)
        throw std::invalid_argument("PVGIS time");
    return epoch(digits(x, 0, 4), digits(x, 4, 2), digits(x, 6, 2), h, m);
}
Weather from_json(std::istream &input, bool tmy) {
    Weather t;
    std::ostringstream buffer;
    buffer << input.rdbuf();
    auto doc = parse_json(buffer.str());
    auto &output = doc.at("outputs");
    t.nested_meta = json_property(doc.at("meta"));
    auto &meta = t.nested_meta.children;
    auto desc = meta.at("inputs");
    meta["inputs"] = json_property(doc.at("inputs"));
    meta["inputs"].children["descriptions"] = desc;
    if (tmy)
        meta["months_selected"] = json_property(output.at("months_selected"));
    std::string time = tmy ? "time(UTC)" : "time";
    for (const auto &x : output.at(tmy ? "tmy_hourly" : "hourly")) {
        if (t.columns.empty())
            for (const auto &[k, value] : x.items())
                if (k != time)
                    t.columns.push_back(k);
        t.utc.push_back(timestamp(x.at(time).get<std::string>()));
        auto &row = t.rows.emplace_back();
        for (auto &col : t.columns)
            row.push_back(json_value(x.at(col)));
    }
    return t;
}
Weather from_csv(std::istream &in, bool tmy) {
    Weather t;
    auto &meta = t.nested_meta.children;
    auto &inputs = meta["inputs"].children;
    auto take = [&]() {
        std::string s;
        if (!std::getline(in, s))
            throw std::invalid_argument("PVGIS header");
        return trim(s);
    };
    auto value = [](const std::string &s) {
        auto i = s.find(':');
        if (i == s.npos)
            throw std::invalid_argument("PVGIS metadata");
        return trim(s.substr(i + 1));
    };
    for (auto key : {"latitude", "longitude", "elevation"})
        inputs[key].value = required_number(value(take()));
    if (tmy) {
        if (auto s = take(); s.starts_with("Irradiance Time Offset")) {
            inputs["irradiance time offset"].value = required_number(value(s));
            take();
        }
        for (int i = 0; i < 12; ++i) {
            Strings parts;
            read(in, parts);
            auto &month = meta["months_selected"].children[std::to_string(i)].children;
            month["month"].value = i + 1LL;
            month["year"].value = std::stoll(parts.at(1));
        }
        read(in, t.columns);
    } else {
        inputs["radiation_database"].value = value(take());
        for (;;) {
            auto s = take();
            if (s.starts_with("time,")) {
                std::istringstream labels(s);
                read(labels, t.columns);
                break;
            }
            if (!s.empty())
                inputs[s.substr(0, s.find(':'))].value = value(s);
        }
    }
    if (t.columns.empty())
        throw std::invalid_argument("PVGIS columns");
    t.columns.erase(t.columns.begin());
    Strings row;
    while ((!tmy || t.rows.size() < 8760) && read(in, row)) {
        if (trim(row.front()).empty())
            break;
        t.utc.push_back(timestamp(trim(row.front())));
        row.erase(row.begin());
        add(t, row);
    }
    if (tmy && t.rows.size() != 8760)
        throw std::invalid_argument("Incomplete typical year");
    std::string s;
    while (std::getline(in, s))
        if (auto i = s.find(':'); i != s.npos)
            meta["descriptions"].children[trim(s.substr(0, i))].value = value(s);
    return t;
}
Weather parse(std::istream &in, const std::string &format, bool tmy, bool map) {
    Weather t;
    if (format == "json")
        t = from_json(in, tmy);
    else if (format == "csv")
        t = from_csv(in, tmy);
    else if (tmy && format == "epw")
        t = read_epw(in);
    else
        throw std::invalid_argument("PVGIS format");
    if (map)
        rename(t, names);
    return t;
}
} // namespace
Weather read_pvgis_hourly(std::istream &in, const std::string &format, bool map) {
    return parse(in, format, false, map);
}
Weather read_pvgis_tmy(std::istream &in, const std::string &format, bool map) {
    return parse(in, format, true, map);
}
} // namespace pvlib::iotools
