// Adapted from pvlib-python 0.16.1 scaling.py (LICENSE.pvlib).
#include <pvlib/scaling.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <numeric>
#include <stdexcept>
namespace pvlib::scaling {
Positions latlon_to_xy(const Positions &points) {
    if (points.empty())
        return {};
    double mean = 0;
    for (auto p : points)
        mean += p[0] / points.size();
    constexpr double scale = 6371008.7714 * tools::detail::radians;
    Positions out;
    for (auto p : points)
        out.push_back({p[1] * (scale * tools::cosd(mean)), p[0] * scale});
    return out;
}
namespace {
// Padded, centred rolling mean with missing windows filled from the next
// valid result, or the last valid result at the right boundary.
Series average(const Series &padded, double half) {
    size_t n = padded.size(), left = 0, right = 0, count = 0;
    size_t width = size_t(std::min(half, double(n)));
    Series mean(n, NAN);
    double sum = 0;
    for (size_t i = 0; i < n; ++i) {
        while (right < std::min(n, i + width)) {
            double x = padded[right++];
            if (std::isfinite(x)) {
                sum += x;
                ++count;
            }
        }
        while (left + width < i) {
            double x = padded[left++];
            if (std::isfinite(x)) {
                sum -= x;
                --count;
            }
        }
        if (count)
            mean[i] = sum / count;
        else
            sum = 0;
    }
    for (size_t i = n - 1; i > 0; --i)
        if (std::isnan(mean[i - 1]))
            mean[i - 1] = mean[i];
    for (size_t i = 1; i < n; ++i)
        if (std::isnan(mean[i]))
            mean[i] = mean[i - 1];
    return Series(mean.begin() + n / 3 + 1, mean.begin() + 2 * (n / 3) + 1);
}
} // namespace
Variability wvm(const Series &x, const Positions &points, double speed, double dt) {
    if (!(dt > 0 && dt <= 4096) || x.empty() || points.size() < 2 || !(speed > 0))
        throw std::invalid_argument("Invalid sampling, speed or geometry");
    Series padded(x.rbegin(), x.rend());
    padded.insert(padded.end(), x.begin(), x.end());
    padded.insert(padded.end(), x.rbegin(), x.rend());
    Series distances;
    for (size_t i = 0; i < points.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            distances.push_back(
                std::hypot(points[i][0] - points[j][0], points[i][1] - points[j][1]));
    const double stations = double(points.size());
    int levels = 13 - int(std::ceil(std::log(dt) / std::log(2.)));
    Variability out;
    out.smoothed.resize(x.size());
    Series previous = x;
    for (int level = 0; level < levels; ++level) {
        double scale = std::ldexp(dt, level);
        out.times.push_back(scale);
        Series band = previous;
        double factor = 1;
        if (level + 1 < levels) {
            previous = average(padded, std::ldexp(1., level));
            for (size_t i = 0; i < x.size(); ++i)
                band[i] -= previous[i];
            double rho = 0;
            for (double d : distances)
                rho += std::exp(-2 / speed * d / scale);
            factor = std::sqrt((stations + 2 * rho) / (stations * stations));
        }
        for (size_t i = 0; i < x.size(); ++i)
            out.smoothed[i] += factor * band[i];
        out.wavelet.push_back(band);
    }
    return out;
}
} // namespace pvlib::scaling
