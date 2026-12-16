// From pvlib-python 0.16.1 clearsky.py. See LICENSE.pvlib.
#include <pvlib/clearsky.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace pvlib::clearsky {
static Thresholds infer_thresholds(double dt) {
    if (!(dt >= 1 && dt <= 30))
        throw std::invalid_argument("Expected interval from 1 to 30 minutes");
    auto interp = [dt](double a, double b, double c, double d) {
        if (dt <= 5)
            return a + (b - a) / 4 * (dt - 1);
        if (dt <= 15)
            return b + (c - b) / 10 * (dt - 5);
        return c + (d - c) / 15 * (dt - 15);
    };
    return {
        interp(50, 60, 90, 120), 75, interp(60, 65, 75, 90), -45, 80, interp(.005, .01, .032, .07),
        interp(50, 60, 75, 96)};
}
Detection detect_clearsky(const std::vector<double> &y, const std::vector<double> &x, double step,
                          bool infer, Thresholds lim, int max_iterations) {
    if (infer)
        lim = infer_thresholds(step);
    size_t n = y.size();
    double width = std::floor(lim.window_length / step);
    if (n != x.size() || !(step > 0 && width >= 3 && width <= n) || max_iterations <= 0)
        throw std::invalid_argument("Invalid detection window or sample count");
    size_t w = static_cast<size_t>(width);
    Detection r;
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    for (auto v : {&r.samples, &r.mean_diff_flag, &r.max_diff_flag, &r.line_length_flag,
                   &r.slope_nstd_flag, &r.slope_max_flag, &r.mean_nan_flag, &r.windows})
        v->resize(n);
    for (auto v : {&r.mean_diff, &r.max_diff, &r.line_length, &r.slope_nstd, &r.slope_max})
        v->resize(n, nan);
    struct Stats {
        double my = 0, mx = 0, py = -std::numeric_limits<double>::infinity(), px = py, length = 0;
    };
    std::vector<Stats> stats(n - w + 1);
    auto maximum = [](double a, double b) { return std::isnan(b) ? b : std::max(a, b); };
    auto length = [step](double d) { return std::sqrt(d * d + step * step); };
    for (size_t i = 0; i < stats.size(); ++i) {
        auto &s = stats[i];
        double mean = 0;
        for (size_t j = i; j < i + w; ++j) {
            s.my += y[j];
            s.mx += x[j];
            s.py = maximum(s.py, y[j]);
            s.px = maximum(s.px, x[j]);
            if (j > i) {
                double dy = y[j] - y[j - 1];
                s.length += length(dy);
                mean += dy / step;
            }
        }
        s.my /= w;
        s.mx /= w;
        mean /= w - 1;
        double ss = 0;
        for (size_t j = i + 1; j < i + w; ++j) {
            double d = (y[j] - y[j - 1]) / step - mean;
            ss += d * d;
        }
        r.slope_nstd[i + w / 2] = std::sqrt(ss / (w - 2)) / s.my;
    }
    for (int it = 0; it < max_iterations; ++it) {
        std::fill(r.samples.begin(), r.samples.end(), false);
        double a = r.alpha;
        for (size_t i = 0; i < stats.size(); ++i) {
            auto &s = stats[i];
            size_t k = i + w / 2;
            double line = 0, largest = 0;
            for (size_t j = i + 1; j < i + w; ++j) {
                line += length(a * x[j] - a * x[j - 1]);
                largest = maximum(largest, std::abs((y[j] - a * x[j]) - (y[j - 1] - a * x[j - 1])));
            }
            r.line_length[k] = s.length - line;
            r.slope_max[k] = largest;
            r.mean_diff_flag[k] = std::abs(s.my - a * s.mx) < lim.mean_diff;
            r.max_diff_flag[k] = std::abs(s.py - a * s.px) < lim.max_diff;
            r.line_length_flag[k] = r.line_length[k] > lim.lower_line_length &&
                                    r.line_length[k] < lim.upper_line_length;
            r.slope_nstd_flag[k] = r.slope_nstd[k] < lim.var_diff;
            r.slope_max_flag[k] = largest < lim.slope_dev;
            r.mean_nan_flag[k] = s.mx != 0 && !std::isnan(s.mx);
            r.windows[k] = r.mean_diff_flag[k] && r.max_diff_flag[k] && r.line_length_flag[k] &&
                           r.slope_nstd_flag[k] && r.slope_max_flag[k] && r.mean_nan_flag[k];
            if (r.windows[k])
                std::fill_n(r.samples.begin() + i, w, true);
        }
        double xx = 0, xy = 0;
        for (size_t j = 0; j < n; ++j)
            if (r.samples[j]) {
                xx += x[j] * x[j];
                xy += y[j] * x[j];
            }
        if (xx != 0)
            r.alpha = xy / xx;
        if (std::nearbyint(r.alpha * 10000) == std::nearbyint(a * 10000)) {
            r.converged = true;
            break;
        }
    }
    // Upstream recomputes these two differences at the final scale only.
    for (size_t i = 0; i < stats.size(); ++i) {
        auto &s = stats[i];
        r.mean_diff[i + w / 2] = std::abs(s.my - r.alpha * s.mx);
        r.max_diff[i + w / 2] = std::abs(s.py - r.alpha * s.px);
    }
    return r;
}
} // namespace pvlib::clearsky
