#pragma once
#include <vector>
#include <cstdint>
#include <array>
#include <istream>
#include <pvlib/irradiance.hpp>
namespace pvlib::clearsky {
using irradiance::Components;
// Angles in degrees, heights m, fluxes W/m^2, pressure Pa and water cm.
Components ineichen(double apparent_zenith, double absolute_airmass, double linke,
                    double altitude = 0, double extra = 1364, bool perez_enhancement = false);
double haurwitz(double apparent_zenith);
Components simplified_solis(double apparent_elevation, double aod700 = .1, double water = 1,
                            double pressure = 101325, double extra = 1364);
struct Bird {
    double direct_horizontal, ghi, dni, dhi;
};
Bird bird(double zenith, double relative_airmass, double aod380, double aod500, double water,
          double ozone = .3, double pressure = 101325, double extra = 1364, double asymmetry = .85,
          double albedo = .2);

using Monthly = std::array<std::uint8_t, 12>;
struct GridIndex {
    int row, column;
};
GridIndex linke_index(double latitude, double longitude);
// Seekable binary grid exported with tools/export_linke.py.
Monthly read_linke(std::istream &grid, double latitude, double longitude);
double lookup_linke_turbidity(const Monthly &cell, int utc_year, int utc_day_of_year,
                              bool interpolate = true);

struct Thresholds {
    double window_length = 10, mean_diff = 75, max_diff = 75, lower_line_length = -5,
           upper_line_length = 10, var_diff = .005, slope_dev = 8;
};
struct Detection {
    std::vector<bool> samples, mean_diff_flag, max_diff_flag, line_length_flag, slope_nstd_flag,
        slope_max_flag, mean_nan_flag, windows;
    std::vector<double> mean_diff, max_diff, line_length, slope_nstd, slope_max;
    double alpha = 1;
    bool converged = false;
};
// Equally spaced measurements and modeled irradiance in W/m^2.
Detection detect_clearsky(const std::vector<double> &measured, const std::vector<double> &clear,
                          double interval_minutes, bool infer_limits = false,
                          Thresholds limits = {}, int max_iterations = 20);
} // namespace pvlib::clearsky
