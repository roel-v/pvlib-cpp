#pragma once
#include <array>
#include <vector>
namespace pvlib::scaling {
using Series = std::vector<double>;
using Positions = std::vector<std::array<double, 2>>;
// Latitude and longitude in degrees to equirectangular x,y in metres.
Positions latlon_to_xy(const Positions &coordinates);
struct Variability {
    Series smoothed;
    std::vector<Series> wavelet;
    Series times;
};
// Positions in metres, speed in m/s, uniform time step in seconds.
Variability wvm(const Series &clearsky_index, const Positions &positions, double cloud_speed,
                double dt);
} // namespace pvlib::scaling
