// pvlib 0.16.1 iotools/{epw,tmy}.py (LICENSE.pvlib)
#include "weather_internal.hpp"
#include <algorithm>
#include <sstream>
#include <cmath>
namespace pvlib::iotools {
size_t Weather::index(const std::string &column) const {
    auto i = std::find(columns.begin(), columns.end(), column);
    if (i == columns.end())
        throw std::out_of_range(column);
    return i - columns.begin();
}
double Weather::numeric(size_t i, const std::string &name) const {
    auto &v = rows.at(i).at(index(name));
    return std::holds_alternative<std::monostate>(v) ? NAN : number(v);
}
namespace records {
namespace {
bool leap(int y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); }
int days(int y, int m) {
    constexpr int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12)
        throw std::invalid_argument("Month");
    return lengths[m - 1] + (m == 2 && leap(y));
}
} // namespace
std::int64_t epoch(int y, int m, int d, int h, int minute, int sec) {
    if (y < 1 || y > 9999 || d < 1 || d > days(y, m))
        throw std::invalid_argument("Calendar date");
    int previous = y - 1;
    std::int64_t count =
        365 * previous + previous / 4 - previous / 100 + previous / 400 - 719162 + d - 1;
    for (int i = 1; i < m; ++i)
        count += days(y, i);
    return count * 86400 + h * 3600LL + minute * 60LL + sec;
}
void rename(Weather &t, const Mapping &names) {
    for (auto &x : t.columns)
        if (names.count(x))
            x = names.at(x);
}
void add(Weather &t, const Strings &row) {
    if (row.size() > t.columns.size())
        throw std::invalid_argument("Extra weather fields");
    auto &v = t.rows.emplace_back();
    v.reserve(t.columns.size());
    for (auto &x : row)
        v.push_back(scalar(x));
    v.resize(t.columns.size());
}
void skip(std::istream &input, int n) {
    std::string line;
    while (n-- > 0)
        if (!std::getline(input, line))
            throw std::invalid_argument("Short header");
}
} // namespace records
using namespace records;
namespace {
#include "weather_tables.inc"
Weather location(std::istream &input, const Strings &names) {
    Weather t;
    Strings row;
    if (!read(input, row) || row.size() < names.size())
        throw std::invalid_argument("Location header");
    for (size_t i = 0; i < names.size(); ++i) {
        auto k = names[i];
        if (k == "TZ" || k == "latitude" || k == "longitude" || k == "altitude" || k == "USAF")
            t.meta[k] = scalar(row[i]);
        else
            t.meta[k] = row[i];
    }
    t.offset_seconds = int(number(t.meta.at("TZ")) * 3600);
    return t;
}
} // namespace
Weather read_epw(std::istream &input, std::optional<int> year) {
    auto t = location(input, {"loc", "city", "state-prov", "country", "data_type", "WMO_code",
                              "latitude", "longitude", "TZ", "altitude"});
    skip(input, 7);
    t.columns = epw_names;
    Strings row;
    while (read(input, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        add(t, row);
        if (year)
            t.rows.back()[0] = static_cast<long long>(*year);
        t.utc.push_back(epoch(year.value_or(std::stoi(row.at(0))), std::stoi(row.at(1)),
                              std::stoi(row.at(2)), std::stoi(row.at(3)) - 1) -
                        t.offset_seconds);
    }
    return t;
}
Weather read_tmy3(std::istream &input, std::optional<int> year, bool map) {
    auto t = location(input, {"USAF", "Name", "State", "TZ", "latitude", "longitude", "altitude"});
    read(input, t.columns);
    auto date = t.index("Date (MM/DD/YYYY)"), time = t.index("Time (HH:MM)");
    if (map)
        rename(t, tmy_map);
    Strings row;
    int m = 0, d = 0, h = 0, minute = 0;
    while (read(input, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        std::istringstream a(row.at(date)), b(row.at(time));
        char sep;
        int y;
        if (!(a >> m >> sep >> d >> sep >> y) || !(b >> h >> sep >> minute))
            throw std::invalid_argument("TMY date");
        if (h == 24) {
            h = 0;
            if (++d > days(y, m)) {
                d = 1;
                if (++m > 12) {
                    m = 1;
                    ++y;
                }
            }
        }
        if (m == 2 && d == 29) {
            m = 3;
            d = 1;
        }
        add(t, row);
        t.utc.push_back(epoch(year.value_or(y), m, d, h, minute) - t.offset_seconds);
    }
    if (year && !t.utc.empty())
        t.utc.back() = epoch(*year + 1, m, d, h, minute) - t.offset_seconds;
    return t;
}
Weather read_tmy2(std::istream &input) {
    Weather t;
    std::string line, id, city, state, ns, ew;
    std::getline(input, line);
    std::istringstream header(line);
    double lat, lm, lon, om, alt;
    int zone;
    if (!(header >> id >> city >> state >> zone >> ns >> lat >> lm >> ew >> lon >> om >> alt))
        throw std::invalid_argument("TMY2 header");
    t.meta = {{"WBAN", id},
              {"City", city},
              {"State", state},
              {"TZ", double(zone)},
              {"latitude", (lat + lm / 60) * (ns == "N" ? 1 : -1)},
              {"longitude", (lon + om / 60) * (ew == "E" ? 1 : -1)},
              {"altitude", alt}};
    t.offset_seconds = zone * 3600;
    t.columns = tm2_names;
    int y = 0;
    while (std::getline(input, line)) {
        size_t pos = 1;
        auto &row = t.rows.emplace_back();
        for (int w : widths) {
            auto x = line.substr(pos, std::abs(w));
            pos += std::abs(w);
            if (w < 0)
                row.push_back(x);
            else
                row.emplace_back(std::stod(x));
        }
        if (!y)
            y = int(number(row[0])) + 1900;
        t.utc.push_back(
            epoch(y, int(number(row[1])), int(number(row[2])), int(number(row[3])) - 1) -
            t.offset_seconds);
    }
    return t;
}
} // namespace pvlib::iotools
