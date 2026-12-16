// Adapted from pvlib 0.16.1 iotools/{psm4,midc,srml,solaranywhere}.py
#include "weather_internal.hpp"
#include <algorithm>
#include <sstream>
namespace pvlib::iotools {
using namespace records;
namespace {
#include "station_tables.inc"
std::int64_t local(std::string text) {
    int m, d, y, h, min;
    char c;
    std::istringstream s(text);
    if (!(s >> m >> c >> d >> c >> y >> h >> c >> min))
        throw std::invalid_argument("Local date and time");
    return epoch(y, m, d, h, min);
}
void latin(Strings &fields) {
    for (auto &x : fields) {
        std::string utf;
        for (unsigned char c : x) {
            if (c < 128)
                utf += char(c);
            else {
                utf += char(192 | (c >> 6));
                utf += char(128 | (c & 63));
            }
        }
        x = utf;
    }
}
} // namespace
Weather read_nsrdb_psm4(std::istream &input, bool map) {
    Weather t;
    Strings keys, row;
    if (!read(input, keys) || !read(input, row) || !read(input, t.columns))
        throw std::invalid_argument("PSM4 header");
    for (size_t i = 0; i < std::min(keys.size(), row.size()); ++i)
        t.meta[keys[i]] = row[i];
    for (auto key : {"Time Zone", "Local Time Zone", "Latitude", "Longitude", "Elevation"})
        t.meta.at(key) = scalar(std::get<std::string>(t.meta.at(key)));
    t.offset_seconds = int(number(t.meta.at("Time Zone")) * 3600);
    if (map) {
        rename(t, psm4_map);
        for (auto &[a, b] : Mapping{
                 {"Latitude", "latitude"}, {"Longitude", "longitude"}, {"Elevation", "altitude"}}) {
            t.meta[b] = t.meta.at(a);
            t.meta.erase(a);
        }
    }
    auto &cols = t.columns;
    cols.back() = trim(cols.back());
    cols.erase(std::remove(cols.begin(), cols.end(), ""), cols.end());
    while (read(input, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        if (row.size() > cols.size())
            row.resize(cols.size());
        auto get = [&](const char *key) { return std::stoi(row.at(t.index(key))); };
        t.utc.push_back(epoch(get("Year"), get("Month"), get("Day"), get("Hour"), get("Minute")) -
                        t.offset_seconds);
        add(t, row);
    }
    return t;
}
Weather read_midc(std::istream &input, const Mapping &map, bool raw) {
    Weather t;
    read(input, t.columns);
    for (size_t i = 0; i < t.columns.size(); ++i)
        if (t.columns[i].empty())
            t.columns[i] = "Unnamed: " + std::to_string(i);
    static const std::map<std::string, int> zones{
        {"PST", -8}, {"MST", -7}, {"CST", -6}, {"EST", -5}, {"HST", -10}, {"UTC", 0}, {"GMT", 0}};
    t.offset_seconds = zones.at(t.columns.at(raw ? 3 : 1)) * 3600;
    Strings row;
    while (read(input, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        if (raw) {
            row.resize(t.columns.size());
            int time = std::stoi(row.at(3));
            t.utc.push_back(
                epoch(std::stoi(row.at(t.index("Year"))), 1, 1, time / 100, time % 100) +
                (std::stoi(row.at(t.index("DOY"))) - 1) * 86400LL - t.offset_seconds);
        } else
            t.utc.push_back(local(row.at(0) + " " + row.at(1)) - t.offset_seconds);
        add(t, row);
    }
    rename(t, map);
    return t;
}
Weather read_srml(std::istream &input, bool map) {
    Weather t;
    Strings row;
    read(input, row, '\t');
    int year = std::stoi(row.at(1));
    t.offset_seconds = -8 * 3600;
    if (row.size() % 2)
        throw std::invalid_argument("SRML flag missing");
    for (size_t i = 2; i < row.size(); i += 2) {
        auto name = row[i];
        auto key = name.substr(0, name[0] == '7' ? name.size() : 3);
        if (map && srml_map.count(key))
            name = srml_map.at(key) + (key[0] == '7' ? "" : "_" + name.substr(3));
        t.columns.push_back(name);
        t.columns.push_back(name + "_flag");
    }
    std::vector<std::pair<int, int>> times;
    while (read(input, row, '\t')) {
        if (row.size() < 2)
            continue;
        times.emplace_back(std::stoi(row[0]), std::stoi(row[1]));
        row.erase(row.begin(), row.begin() + 2);
        add(t, row);
        auto &v = t.rows.back();
        for (size_t i = 1; i < v.size(); i += 2)
            if (!std::holds_alternative<std::monostate>(v[i]) && number(v[i]) == 99)
                v[i - 1] = std::monostate{};
    }
    int step = times.at(1).second - times.at(0).second;
    for (auto [day, time] : times) {
        time -= step;
        if (step != 100 && time % 100 > 60)
            time -= 40;
        t.utc.push_back(epoch(year, 1, 1, time / 100, time % 100) + (day - 1) * 86400LL -
                        t.offset_seconds);
    }
    return t;
}
Weather read_solaranywhere(std::istream &input, bool map) {
    Weather t;
    Strings row;
    read(input, row);
    latin(row);
    size_t i = 0;
    for (auto key : {"USAF", "name", "state", "TZ", "latitude", "longitude", "altitude"}) {
        t.meta[key] = (i == 1 || i == 2) ? Value(row.at(i)) : scalar(row.at(i));
        ++i;
    }
    t.offset_seconds = int(number(t.meta.at("TZ")) * 3600);
    for (; i < row.size(); ++i) {
        std::istringstream parts(row[i]);
        std::string item;
        while (std::getline(parts, item, '/')) {
            auto pos = item.find(':');
            if (pos == item.npos)
                continue;
            auto key = trim(item.substr(0, pos)), v = trim(item.substr(pos + 1));
            t.meta[key] = key == "LatLon Resolution" ? scalar(v) : Value(v);
        }
    }
    read(input, t.columns);
    latin(t.columns);
    auto col = t.index("ObservationTime(LST)");
    if (map)
        rename(t, solaranywhere_map);
    while (read(input, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        latin(row);
        t.utc.push_back(local(row.at(col)) - t.offset_seconds);
        add(t, row);
        for (auto &v : t.rows.back())
            if ((v.index() == 1 || v.index() == 2) && number(v) == -999)
                v = std::monostate{};
    }
    return t;
}
} // namespace pvlib::iotools
