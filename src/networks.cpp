// NOAA readers adapted from pvlib-python 0.16.1 iotools/{crn,solrad,surfrad}.py
#include "weather_internal.hpp"
#include <sstream>
#include <algorithm>
namespace pvlib::iotools {
using namespace records;
namespace {
using Widths = std::vector<size_t>;
#include "network_tables.inc"
Strings fixed(const std::string &line, const Widths &widths) {
    Strings fields;
    size_t start = 0;
    for (auto width : widths) {
        fields.push_back(start >= line.size() ? "" : trim(line.substr(start, width)));
        start += width;
    }
    return fields;
}
bool equals(const Value &v, double x) {
    return (std::holds_alternative<long long>(v) || std::holds_alternative<double>(v)) &&
           number(v) == x;
}
Weather radiation(std::istream &input, const Strings &names, const Widths &widths) {
    Weather t;
    t.columns = names;
    std::string line;
    std::getline(input, line);
    bool solrad = !widths.empty();
    t.meta[solrad ? "station_name" : "name"] = trim(line);
    std::getline(input, line);
    std::istringstream meta(line);
    double lat, lon, alt;
    if (!(meta >> lat >> lon >> alt))
        throw std::invalid_argument("NOAA header");
    t.meta["latitude"] = lat;
    t.meta["longitude"] = lon;
    t.meta[solrad ? "altitude" : "elevation"] = alt;
    std::string s, last;
    while (meta >> s) {
        last = s;
        if (solrad)
            break;
    }
    t.meta[solrad ? "TZ" : "surfrad_version"] = std::stoll(last);
    if (!solrad)
        t.meta["tz"] = std::string("UTC");
    while (std::getline(input, line)) {
        if (trim(line).empty())
            continue;
        Strings row;
        if (solrad)
            row = fixed(line, widths);
        else {
            std::istringstream in(line);
            while (in >> s)
                row.push_back(s);
        }
        t.utc.push_back(epoch(std::stoi(row.at(0)), std::stoi(row.at(2)), std::stoi(row.at(3)),
                              std::stoi(row.at(4)), std::stoi(row.at(5))));
        add(t, row);
        for (auto &v : t.rows.back())
            if (equals(v, -9999.9))
                v = std::monostate{};
    }
    return t;
}
} // namespace
Weather read_crn(std::istream &input, bool map) {
    Weather t;
    t.columns = crn_names;
    std::string line;
    while (std::getline(input, line)) {
        if (trim(line).empty())
            continue;
        auto fields = fixed(line, crn_widths);
        if (std::all_of(fields.begin(), fields.end(), [](auto &x) { return x.empty(); }))
            continue;
        auto date = std::stoi(fields.at(1)), time = std::stoi(fields.at(2));
        t.utc.push_back(epoch(date / 10000, date / 100 % 100, date % 100, time / 100, time % 100));
        add(t, fields);
        for (size_t i = 0; i < fields.size(); ++i) {
            auto it = sentinels.find(t.columns[i]);
            auto &value = t.rows.back()[i];
            if (it != sentinels.end() &&
                (equals(value, it->second) || fields[i] == std::string(6, '\0')))
                value = std::monostate{};
        }
    }
    if (map)
        rename(t, crn_map);
    return t;
}
Weather read_solrad(std::istream &input, bool madison) {
    return madison ? radiation(input, madison_names, madison_widths)
                   : radiation(input, solrad_names, solrad_widths);
}
Weather read_surfrad(std::istream &input, bool map) {
    auto t = radiation(input, surfrad_names, {});
    if (map)
        rename(t, surfrad_map);
    return t;
}
} // namespace pvlib::iotools
