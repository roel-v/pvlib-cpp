#include <iterator>
// Scalar datetime and array helpers from pvlib-python 0.16.1 tools.py.
#include <pvlib/dates.hpp>
#include "weather_internal.hpp"
#include <algorithm>
#include <cmath>
namespace pvlib::tools {
using iotools::records::epoch;
namespace {
const auto origin = epoch(1899, 12, 31, 12);
void validate(int offset) {
    if (offset <= -86400 || offset >= 86400)
        throw std::invalid_argument("UTC offset");
}
} // namespace
TimeZone::TimeZone(std::string name, int fixed)
    : key(std::move(name)), changes{{epoch(1, 1, 1) - 86400, fixed}},
      end(epoch(9999, 12, 31) + 172800) {
    validate(fixed);
}
TimeZone TimeZone::read(std::istream &in) {
    std::string name;
    std::int64_t start, stop, t;
    int value;
    if (!(in >> name >> start >> stop >> value) || start >= stop ||
        start < epoch(1, 1, 1) - 86400 || stop > epoch(9999, 12, 31) + 172800)
        throw std::invalid_argument("Time zone header");
    TimeZone zone(name, value);
    zone.changes.front().first = start;
    zone.end = stop;
    while (in >> std::ws && !in.eof()) {
        if (!(in >> t >> value) || t <= zone.changes.back().first || t >= stop)
            throw std::invalid_argument("Transition order");
        validate(value);
        zone.changes.emplace_back(t, value);
    }
    return zone;
}
int TimeZone::offset(double utc) const {
    if (!(utc >= changes.front().first && utc < end))
        throw std::out_of_range("Time zone coverage");
    return std::prev(std::upper_bound(changes.begin(), changes.end(), utc,
                                      [](double x, const auto &y) { return x < y.first; }))
        ->second;
}
double TimeZone::utc(const Civil &x) const {
    if (x.hour < 0 || x.hour > 23 || x.minute < 0 || x.minute > 59 || x.second < 0 ||
        x.second > 59 || x.microsecond < 0 || x.microsecond >= 1000000 || x.fold < 0 || x.fold > 1)
        throw std::invalid_argument("Local time");
    auto wall = epoch(x.year, x.month, x.day, x.hour, x.minute, x.second);
    int current = changes.front().second;
    for (auto [when, next] : changes) {
        // fold=0 picks the pre-transition offset in both repeated and skipped hours.
        if (wall < when + (x.fold ? std::min(next, current) : std::max(next, current)))
            break;
        current = next;
    }
    double stamp = double(wall - current) + x.microsecond / 1e6;
    offset(stamp);
    return stamp;
}
Civil TimeZone::local(double utc) const {
    auto z = offset(utc);
    auto value = std::llround(utc * 1e6);
    auto micros = (value % 1000000 + 1000000) % 1000000;
    auto stamp = (value - micros) / 1000000 + z;
    if (stamp < epoch(1, 1, 1) || stamp >= epoch(9999, 12, 31) + 86400)
        throw std::out_of_range("Civil date");
    int year = 1, hi = 10000;
    while (hi - year > 1) {
        int mid = (hi + year) / 2;
        if (epoch(mid, 1, 1) <= stamp)
            year = mid;
        else
            hi = mid;
    }
    int month = 1;
    while (month < 12 && epoch(year, month + 1, 1) <= stamp)
        ++month;
    int elapsed = int(stamp - epoch(year, month, 1));
    Civil date{
        year,         month,      elapsed / 86400 + 1, elapsed / 3600 % 24, elapsed / 60 % 60,
        elapsed % 60, int(micros)};
    auto it = std::prev(std::upper_bound(changes.begin(), changes.end(), utc,
                                         [](double x, const auto &y) { return x < y.first; }));
    date.fold = it != changes.begin() && utc - it->first < std::prev(it)->second - z;
    return date;
}
int day_of_year(Civil d) {
    return int((epoch(d.year, d.month, d.day) - epoch(d.year, 1, 1)) / 86400) + 1;
}
double localize_to_utc(const Civil &t, const TimeZone &zone) { return zone.utc(t); }
double datetime_to_djd(const Civil &t, const TimeZone &zone) {
    return (zone.utc(t) - origin) / 86400;
}
Civil djd_to_datetime(double days, const TimeZone &zone) {
    return zone.local(std::nearbyint(days * 86400e6) / 1e6 + origin);
}
const Index *get_pandas_index(std::initializer_list<const Index *> indices) {
    for (auto p : indices)
        if (p)
            return p;
    return nullptr;
}
std::vector<double> normalize_max2one(std::vector<double> x) {
    return normalize_max2one(std::move(x), false);
}
std::vector<double> normalize_max2one(std::vector<double> x, bool skip_nan) {
    if (x.empty())
        throw std::invalid_argument("Empty array");
    double peak = 0;
    for (double v : x) {
        if (std::isnan(v)) {
            if (skip_nan)
                continue;
            peak = v;
            break;
        }
        peak = std::max(peak, std::abs(v));
    }
    for (double &v : x)
        v /= peak;
    return x;
}
std::vector<std::vector<double>> normalize_max2one(std::vector<std::vector<double>> x) {
    for (auto &row : x)
        row = normalize_max2one(std::move(row));
    return x;
}
} // namespace pvlib::tools
