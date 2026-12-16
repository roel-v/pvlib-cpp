// pvlib-python 0.16.1 snow.py and soiling.py (LICENSE.pvlib)
#include <pvlib/losses.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <stdexcept>
namespace pvlib {
namespace {
using snow::Series;
void times(const Series &t, const Series &x, size_t minimum, bool ordered = true) {
    if (x.size() != t.size() || x.size() < minimum)
        throw std::invalid_argument("Series length");
    for (size_t i = 0; i < t.size(); ++i)
        if (!std::isfinite(t[i]) || (ordered && i && t[i] <= t[i - 1]))
            throw std::invalid_argument("Timestamp order");
}
double at(const Series &x, size_t i, size_t n) {
    if (x.size() == 1)
        return x[0];
    if (x.size() != n)
        throw std::invalid_argument("Unaligned data");
    return x[i];
}
double dt(const Series &t, size_t i) {
    if (!i)
        i = 1;
    return t[i] - t[i - 1];
}
Series rolling(const Series &t, const Series &rain, double window) {
    times(t, rain, 2);
    if (window <= 0)
        throw std::invalid_argument("Rolling window");
    Series out;
    size_t first = 0, count = 0;
    double sum = 0;
    for (size_t i = 0; i < t.size(); ++i) {
        while (first < i && t[first] <= t[i] - window) {
            if (!std::isnan(rain[first])) {
                sum -= rain[first];
                --count;
            }
            ++first;
        }
        if (!count)
            sum = 0;
        if (!std::isnan(rain[i])) {
            sum += rain[i];
            ++count;
        }
        out.push_back(count ? sum : NAN);
    }
    return out;
}
} // namespace
namespace snow {
Series fully_covered_nrel(const Series &t, const Series &fall, const Series &depth, double rate,
                          double min_depth) {
    // The standalone flag uses signed intervals even for irregular records.
    times(t, fall, 3, false);
    bool regular = true;
    for (size_t i = 2; i < t.size(); ++i)
        if (t[i] - t[i - 1] != t[1] - t[0])
            regular = false;
    Series out;
    for (size_t i = 0; i < t.size(); ++i) {
        double hourly = (i || regular) ? fall[i] / (dt(t, i) / 3600) : 0;
        out.push_back(hourly > rate && (depth.empty() || at(depth, i, t.size()) >= min_depth));
    }
    return out;
}
Series coverage_nrel(const Series &t, const Series &fall, const Series &poa, const Series &temp,
                     const Series &tilt, const Series &depth, double initial, double rate,
                     double min_depth, double can_slide, double slide_amount) {
    times(t, fall, 3);
    auto covered = fully_covered_nrel(t, fall, depth, rate, min_depth);
    double slid = 0;
    size_t n = t.size();
    for (size_t i = 0; i < n; ++i) {
        if (covered[i]) {
            initial = 1;
            slid = 0;
        }
        double change = 0;
        if (i && !covered[i] && at(temp, i, n) > at(poa, i, n) / can_slide)
            change = slide_amount * tools::sind(at(tilt, i, n)) * dt(t, i) / 3600;
        if (!depth.empty() && at(depth, i, n) < min_depth)
            change = 1;
        if (std::isnan(change)) {
            covered[i] = change;
            continue;
        }
        slid += change;
        covered[i] = std::max(initial - slid, 0.);
    }
    return covered;
}
Series dc_loss_nrel(const Series &coverage, double strings) {
    Series out;
    for (double v : coverage)
        out.push_back(std::ceil(v * strings) / strings);
    return out;
}
Series loss_townsend(const Series &total, const Series &events, double tilt, const Series &rh,
                     const Series &temp, const Series &poa, double slant, double edge,
                     double strings, double repose, double front) {
    size_t n = total.size();
    auto effective = [&](size_t i) {
        double count = at(events, i, n);
        return count > 0 ? .5 * (total[i] / 2.54) * (1 + 1 / std::max(count, 1.)) : 0.;
    };
    double c = tools::cosd(tilt);
    Series out;
    for (size_t i = 0; i < n; ++i) {
        double snow = effective(i ? i - 1 : n - 1) / 3 + 2 * effective(i) / 3;
        double distance = std::max(std::pow(edge * 39.37, 2) - snow * snow, .1);
        double gamma = slant * 39.37 * snow * c / distance * 2 * tools::tand(repose);
        double loss = 57000 * snow * c * c * (1 - .51 * std::exp(-gamma)) * (at(rh, i, n) / 100) /
                      std::pow(at(temp, i, n) + 273.15, 2) / std::pow(at(poa, i, n) / 1000, .67) *
                      strings * front;
        out.push_back(std::clamp(loss, 0., 1.));
    }
    return out;
}
} // namespace snow
namespace soiling {
Series hsu(const Series &t, const Series &rain, double threshold, const Series &tilt,
           const Series &fine, const Series &pm10, double v_fine, double v_coarse,
           double window_seconds) {
    auto out = rolling(t, rain, window_seconds);
    size_t n = t.size();
    double mass = 0, removed = 0;
    for (size_t i = 0; i < n; ++i) {
        double f = at(fine, i, n);
        double amount = (f * v_fine + std::max(at(pm10, i, n) - f, 0.) * v_coarse) * dt(t, i) *
                        tools::cosd(at(tilt, i, n));
        if (std::isnan(amount)) {
            out[i] = amount;
            continue;
        }
        mass += amount;
        if (out[i] >= threshold)
            removed = mass;
        out[i] = 1 - .3437 * std::erf(.17 * std::pow(mass - removed, .8473));
    }
    return out;
}
Series kimber(const Series &t, const Series &rain, double threshold, double rate, double grace_days,
              double maximum, const Series &washes, double initial, double window_hours) {
    auto out = rolling(t, rain, window_hours * 3600);
    std::vector<unsigned char> washed(washes.empty() ? 0 : t.size());
    for (double x : washes) {
        if (!std::isfinite(x))
            throw std::invalid_argument("Nonfinite wash timestamp");
        auto pos = std::lower_bound(t.begin(), t.end(), x);
        if (pos == t.end() || *pos != x)
            throw std::invalid_argument("Wash timestamp outside series");
        washed[pos - t.begin()] = 1;
    }
    double total = initial, removed = 0, last = -INFINITY;
    for (size_t i = 0; i < t.size(); ++i) {
        if (i)
            total += rate * ((t[1] - t[0]) / 86400);
        if (out[i] > threshold)
            last = t[i];
        if (last == t[i] || last > t[i] - grace_days * 86400 ||
            (!washed.empty() && washed[i]))
            removed = total;
        out[i] = total - removed < maximum ? total - removed : maximum;
    }
    return out;
}
} // namespace soiling
} // namespace pvlib
