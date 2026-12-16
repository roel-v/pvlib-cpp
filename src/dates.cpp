#include <iterator>
// Scalar datetime and array helpers from pvlib-python 0.16.1 tools.py.
#include <pvlib/dates.hpp>
#include "calendar.hpp"
#include <algorithm>
#include <cmath>
namespace pvlib::tools {
namespace {
using namespace std::chrono;
constexpr sys_days first_day = year{1} / January / 1;
constexpr sys_days after_last = year{10000} / January / 1;
constexpr auto min_utc = sys_seconds{first_day - days{1}}.time_since_epoch().count();
constexpr auto max_utc = sys_seconds{after_last + days{1}}.time_since_epoch().count();
constexpr auto origin = sys_seconds{sys_days{year{1899} / December / 31} + hours{12}}
                            .time_since_epoch().count();
void validate(int offset) {
    if (offset <= -86400 || offset >= 86400)
        throw std::invalid_argument("UTC offset");
}
} // namespace
TimeZone::TimeZone(std::string name, int fixed)
    : key(std::move(name)), changes{{min_utc, fixed}},
      end(max_utc) {
    validate(fixed);
}
TimeZone TimeZone::read(std::istream &in) {
    std::string name;
    std::int64_t start, stop, t;
    int value;
    if (!(in >> name >> start >> stop >> value) || start >= stop ||
        start < min_utc || stop > max_utc)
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
    const auto local = calendar::timestamp(x.year, x.month, x.day, x.hour, x.minute, x.second);
    const auto wall = local.time_since_epoch().count();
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
    const sys_time<microseconds> stamp{microseconds{std::llround(utc * 1e6)} + seconds{z}};
    const auto day_start = floor<days>(stamp);
    if (day_start < first_day || day_start >= after_last)
        throw std::out_of_range("Civil date");
    const year_month_day ymd{day_start};
    const hh_mm_ss time{stamp - day_start};
    Civil date{int(ymd.year()), int(unsigned(ymd.month())), int(unsigned(ymd.day())),
               int(time.hours().count()), int(time.minutes().count()), int(time.seconds().count()),
               int(time.subseconds().count())};
    auto it = std::prev(std::upper_bound(changes.begin(), changes.end(), utc,
                                         [](double x, const auto &y) { return x < y.first; }));
    date.fold = it != changes.begin() && utc - it->first < std::prev(it)->second - z;
    return date;
}
int day_of_year(Civil d) {
    const auto date = calendar::checked_date(d.year, d.month, d.day);
    return int((date - sys_days{year{d.year} / January / 1}).count()) + 1;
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
