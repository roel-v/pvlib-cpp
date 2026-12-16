// From pvlib-python 0.16.1 temperature.py and pvsystem.py. See LICENSE.pvlib.
#include <pvlib/temperature.hpp>
#include <pvlib/pvsystem.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <stdexcept>
namespace pvlib::temperature {
std::vector<double> prilliman(const std::vector<double> &cell, const std::vector<double> &wind,
                              double interval, double mass, std::array<double, 4> c) {
    if (!(interval > 0) || cell.size() != wind.size())
        throw std::invalid_argument("Invalid sampling interval or unpaired temperatures");
    if (interval >= 20 || cell.empty())
        return cell;
    const size_t window = static_cast<size_t>(std::min(20 / interval, double(cell.size())));
    std::vector<double> result{cell.front()};
    for (size_t i = 1; i < cell.size(); ++i) {
        double p = c[0] + c[1] * wind[i] + c[2] * mass + c[3] * wind[i] * mass;
        double num = 0, den = 0;
        for (size_t j = i > window ? i - window : 0; j < i; ++j) {
            if (std::isnan(cell[j]))
                continue;
            double w = std::exp(-p * ((i - j) * interval * 60));
            num += cell[j] * w;
            den += w;
        }
        result.push_back(num / den);
    }
    return result;
}
std::vector<double> fuentes(const std::vector<Weather> &samples, double noct, double height,
                            double wind_height, double emiss, double absorption, double tilt,
                            double width, double length) {
    if (samples.size() < 2)
        throw std::invalid_argument("Need two timestamps");
    const double x = 2 * (width * length) / (width + length);
    auto convection = [&](double t, double wind, double delta, bool turbulent) {
        double density = .003484 * 101325 / t, vis = .00000024237 * std::pow(t, .76) / density,
               cond = .00021695 * std::pow(t, .84);
        double re = wind * x / vis;
        double forced = turbulent && re > 120000
                            ? .0282 / std::pow(re, .2) * density * wind * 1007 / std::pow(.71, .4)
                            : .86 / std::sqrt(re) * density * wind * 1007 / std::pow(.71, .67);
        double gr = 9.8 / t * delta * std::pow(x, 3) / (vis * vis) * tools::sind(tilt);
        double free_heat = .21 * std::pow(gr * .71, .32) * cond / x;
        return std::pow(std::pow(free_heat, 3) + std::pow(forced, 3), 1. / 3);
    };
    const double rad = emiss * 5.669e-8, ref = 293.15, n = noct + 273.15;
    auto exchange = [rad](double a, double b) { return rad * (a * a + b * b) * (a + b); };
    auto fourth = [](double t) { return std::pow(t, 4); };
    double conv = convection((n + ref) / 2, 1, n - ref, false);
    double back = (absorption * 800 - rad * (fourth(n) - fourth(282.21)) - conv * (n - ref)) /
                  ((exchange(n, ref) + conv) * (n - ref));
    double ground =
        std::min(std::max(std::pow(fourth(n) - back * (fourth(n) - fourth(ref)), .25), ref), n);
    double ratio = (ground - ref) / (n - ref);
    double scale = (absorption * 800 - rad * (2 * fourth(n) - fourth(282.21) - fourth(ground))) /
                   (conv * (n - ref));
    double cap = 11000 * (n > 321.15 ? 1 + (n - 321.15) / 12 : 1);
    double last = ref, prev = 0;
    std::vector<double> out;
    for (size_t i = 0; i < samples.size(); ++i) {
        const auto &row = samples[i];
        auto j = i ? i : 1;
        double dt = samples[j].seconds - samples[j - 1].seconds;
        if (!(dt > 0))
            throw std::invalid_argument("Expected increasing timestamps");
        double air = row.air + 273.15, sun = row.poa * absorption,
               sky = .68 * (.0552 * std::pow(air, 1.5)) + .32 * air;
        double wind = row.wind * std::pow(height / wind_height, .2) + .0001, temp = last;
        for (int k = 0; k < 10; ++k) {
            double h = scale * convection((temp + air) / 2, wind, std::abs(temp - air), true);
            double tg = air + ratio * (temp - air), hs = exchange(temp, sky),
                   hg = exchange(temp, tg);
            double eigen = -(h + hs + hg) / cap * (dt / 3600) * 3600;
            double decay = eigen > -10 ? std::exp(eigen) : 0;
            temp = last * decay +
                   ((1 - decay) * (h * air + hs * sky + hg * tg + prev + (sun - prev) / eigen) +
                    sun - prev) /
                       (h + hs + hg);
        }
        out.push_back(temp - 273.15);
        last = temp;
        prev = sun;
    }
    return out;
}
} // namespace pvlib::temperature
namespace pvlib::pvsystem {
std::vector<double> combine_loss_factors(const std::vector<std::int64_t> &ticks,
                                         const std::vector<std::vector<Loss>> &losses,
                                         std::string_view fill) {
    if (fill == "pad")
        fill = "ffill";
    if (fill == "backfill")
        fill = "bfill";
    if (fill != "ffill" && fill != "bfill" && fill != "exact" && fill != "nearest")
        throw std::invalid_argument("Unknown fill method");
    std::vector<double> out(ticks.size(), 1.);
    for (auto &series : losses) {
        for (size_t i = 1; i < series.size(); ++i)
            if (series[i].tick <= series[i - 1].tick)
                throw std::invalid_argument("Loss timestamps must increase");
        for (size_t i = 0; i < ticks.size(); ++i) {
            auto t = ticks[i];
            auto it = std::lower_bound(series.begin(), series.end(), t,
                                       [](const Loss &x, std::int64_t y) { return x.tick < y; });
            if (it == series.end() || it->tick != t) {
                if (fill == "exact")
                    it = series.end();
                if (fill == "ffill") {
                    if (it != series.begin())
                        --it;
                    else
                        it = series.end();
                }
                if (fill == "nearest" && it != series.begin() &&
                    (it == series.end() ||
                     std::uint64_t(t) - (it - 1)->tick < std::uint64_t(it->tick) - t))
                    --it;
            }
            out[i] *=
                it == series.end() ? std::numeric_limits<double>::quiet_NaN() : 1 - it->fraction;
        }
    }
    for (auto &v : out)
        v = 1 - v;
    return out;
}
} // namespace pvlib::pvsystem
