// pvlib 0.16.1 solarposition.py. No external SPA C source or binary included.
#include <pvlib/astronomy.hpp>
#include <pvlib/tools.hpp>
#include <pvlib/dates.hpp>
#include "ascii.hpp"
#include <numeric>
#include <stdexcept>
namespace pvlib::solarposition {
namespace {
double djd(double seconds) { return (seconds + 2209032000.) / 86400; }
double seconds(double d) { return (std::nearbyint(d * 86400e6) - 2209032000e6) / 1e6; }
} // namespace
EphemPosition pyephem(const EphemEngine &engine, double utc, Observer site) {
    const double date = djd(utc), deg = tools::detail::degrees;
    double el = engine(site, date, "alt") * deg, az = engine(site, date, "az") * deg;
    site.pressure = 0;
    double elevation = engine(site, date, "alt") * deg, azimuth = engine(site, date, "az") * deg;
    return {el, az, elevation, azimuth, 90 - el, 90 - elevation};
}
double pyephem_earthsun_distance(const EphemEngine &engine, double utc) {
    return engine({}, djd(utc), "earth_distance");
}
spa::Events sun_rise_set_transit_ephem(const EphemEngine &engine, double utc, const Observer &site,
                                       std::string direction) {
    ascii::to_lower(direction);
    if (direction != "next" && direction != "previous")
        throw std::invalid_argument("Event direction");
    auto event = [&](std::string attr) {
        return seconds(engine(site, djd(utc), direction + "_" + attr));
    };
    double rise = event("rising"), set = event("setting");
    return {event("transit"), rise, set};
}
double calc_time(const EphemEngine &engine, double lower, double upper, const Observer &site,
                 std::string attr, double value, double tol) {
    auto f = [&](double d) {
        auto x = engine(site, d, attr) - value;
        if (!std::isfinite(x))
            throw std::domain_error("Nonfinite attribute");
        return x;
    };
    if (!std::isfinite(lower) || !std::isfinite(upper) || !std::isfinite(tol) ||
        !(tol > 0) || lower > upper)
        throw std::invalid_argument("Time interval");
    double a = djd(lower), b = djd(upper), fa = f(a), fb = f(b);
    if (!fa)
        return seconds(a);
    if (!fb)
        return seconds(b);
    if (std::signbit(fa) == std::signbit(fb))
        throw std::domain_error("Unbracketed solar attribute");
    for (int i = 0; i < 128; ++i) {
        double mid = std::midpoint(a, b);
        if (mid == a || mid == b || b - a <= tol)
            return seconds(mid);
        double v = f(mid);
        if (!v)
            return seconds(mid);
        if (std::signbit(v) == std::signbit(fa))
            a = mid;
        else
            b = mid;
    }
    throw std::runtime_error("Solar time convergence");
}
Raw spa_c(const SpaEngine &engine, double t, const Observer &site, double dt, bool raw) {
    auto d = tools::TimeZone{}.local(std::floor(t));
    auto r = engine({{"year", double(d.year)},
                     {"month", double(d.month)},
                     {"day", double(d.day)},
                     {"hour", double(d.hour)},
                     {"minute", double(d.minute)},
                     {"second", double(d.second)},
                     {"time_zone", 0},
                     {"latitude", site.latitude},
                     {"longitude", site.longitude},
                     {"elevation", site.altitude},
                     {"pressure", site.pressure / 100},
                     {"temperature", site.temperature},
                     {"delta_t", dt}});
    if (raw) {
        if (r.count("time_zone")) {
            r["timezone"] = r.at("time_zone");
            r.erase("time_zone");
        }
        return r;
    }
    return {{"azimuth", r.at("azimuth")},
            {"apparent_zenith", r.at("zenith")},
            {"apparent_elevation", r.at("e")},
            {"elevation", r.at("e0")},
            {"zenith", 90 - r.at("e0")}};
}
} // namespace pvlib::solarposition
