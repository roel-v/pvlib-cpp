// pvlib 0.16.1 iotools/{epw,tmy}.py (LICENSE.pvlib)
#include "weather_internal.hpp"
#include "calendar.hpp"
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
std::int64_t epoch(int y, int m, int d, int h, int minute, int sec) {
    return calendar::timestamp(y, m, d, h, minute, sec).time_since_epoch().count();
}
int digits(std::string_view text, size_t start, size_t width) {
    if (start > text.size() || width > text.size() - start || !width || width > 9)
        throw std::invalid_argument("Timestamp field width");
    int value = 0;
    for (char c : text.substr(start, width)) {
        if (c < '0' || c > '9')
            throw std::invalid_argument("Timestamp digit");
        value = value * 10 + (c - '0');
    }
    return value;
}
std::int64_t iso_timestamp(std::string_view text) {
    auto invalid = [] { throw std::invalid_argument("ISO timestamp"); };
    if (text.size() < 10 || text[4] != '-' || text[7] != '-')
        invalid();
    auto day = epoch(digits(text, 0, 4), digits(text, 5, 2), digits(text, 8, 2));
    text.remove_prefix(10);
    if (text.empty())
        return day;
    if (text.size() < 6 || (text[0] != 'T' && text[0] != ' ') || text[3] != ':')
        invalid();
    int hour = digits(text, 1, 2), minute = digits(text, 4, 2), second = 0;
    text.remove_prefix(6);
    if (text.starts_with(':')) {
        second = digits(text, 1, 2);
        text.remove_prefix(3);
        // Provider timestamps are stored at whole-second precision.
        if (text.starts_with('.')) {
            text.remove_prefix(1);
            auto count = text.find_first_not_of("0123456789");
            if (!count)
                invalid();
            text.remove_prefix(std::min(count, text.size()));
        }
    }
    if (hour > 24 || minute >= 60 || second >= 60 || (hour == 24 && (minute || second)))
        invalid();
    auto stamp = day + hour * 3600 + minute * 60 + second;
    if (text.empty() || text == "Z")
        return stamp;
    if (text.size() != 6 || (text.front() != '+' && text.front() != '-') || text[3] != ':')
        invalid();
    int h = digits(text, 1, 2), m = digits(text, 4, 2);
    if (h > 23 || m > 59)
        invalid();
    return stamp - (text.front() == '+' ? 1 : -1) * (h * 3600 + m * 60);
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
            const std::chrono::year_month_day next{calendar::checked_date(y, m, d) +
                                                   std::chrono::days{1}};
            y = int(next.year());
            m = unsigned(next.month());
            d = unsigned(next.day());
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
                row.emplace_back(required_number(x));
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
