// From pvlib-python 0.16.1 clearsky.py and tools.py. See LICENSE.pvlib.
#include <pvlib/clearsky.hpp>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <stdexcept>
namespace pvlib::clearsky {
GridIndex linke_index(double lat, double lon) {
    auto index = [](double degrees, double origin, double scale, int n) {
        double pos = (degrees - (origin + 1 / scale / 2)) * scale;
        if (!(pos >= -.500001 && pos <= n - 1 + .500001))
            throw std::invalid_argument("Out of grid");
        pos = std::clamp(pos, 0., double(n - 1));
        int base = static_cast<int>(pos);
        double part = pos - base;
        return base + (part > .5 || (part == .5 && base % 2));
    };
    return {index(lat, 90, -12, 2160), index(lon, -180, 12, 4320)};
}
Monthly read_linke(std::istream &grid, double lat, double lon) {
    auto [row, col] = linke_index(lat, lon);
    Monthly result{};
    grid.seekg((row * 4320 + col) * 12, std::ios::beg);
    if (!grid.read(reinterpret_cast<char *>(result.data()), 12))
        throw std::runtime_error("Cannot read Linke grid cell");
    return result;
}
double lookup_linke_turbidity(const Monthly &cell, int year, int day, bool interpolate) {
    // The Gregorian calendar repeats every 400 years, even for inputs outside chrono's range.
    const std::chrono::year y{year % 400};
    if (day < 1 || day > 365 + y.is_leap())
        throw std::invalid_argument("Invalid day of year");
    int end = 0;
    double prev = -15.5;
    for (int i = 0; i <= 12; ++i) {
        int month = i % 12;
        const int length = unsigned((y / (month + 1) / std::chrono::last).day());
        end += length;
        if (!interpolate && day <= end)
            return cell[month] / 20.;
        double mid = end - length / 2.;
        if (day <= mid) {
            double a = cell[(i + 11) % 12], b = cell[month];
            return std::lerp(a, b, (day - prev) / (mid - prev)) / 20.;
        }
        prev = mid;
    }
    throw std::logic_error("Calendar coverage");
}
} // namespace pvlib::clearsky
