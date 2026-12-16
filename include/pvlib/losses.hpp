#pragma once
#include <vector>
// Times and wash dates in seconds on the same axis. Strictly increasing except fully_covered_nrel.
// Weather and geometry inputs may have length one. Snow in cm, rain in mm.
// Townsend takes monthly POA in Wh/m², heights in metres and humidity in percent.
namespace pvlib::snow {
using Series = std::vector<double>;
Series fully_covered_nrel(const Series &t, const Series &fall, const Series &depth = {},
                          double rate = 1, double min_depth = 1);
Series coverage_nrel(const Series &t, const Series &fall, const Series &poa, const Series &temp,
                     const Series &tilt, const Series &depth = {}, double initial = 0,
                     double rate = 1, double min_depth = 1, double can_slide = -80,
                     double slide_amount = .197);
Series dc_loss_nrel(const Series &coverage, double strings);
Series loss_townsend(const Series &total, const Series &events, double tilt, const Series &rh,
                     const Series &temp, const Series &poa, double slant, double edge,
                     double strings = 1, double repose = 40, double front = 1);
} // namespace pvlib::snow
namespace pvlib::soiling {
using snow::Series;
Series hsu(const Series &t, const Series &rain, double threshold, const Series &tilt,
           const Series &fine, const Series &pm10, double v_fine = .0009, double v_coarse = .004,
           double window_seconds = 3600);
Series kimber(const Series &t, const Series &rain, double threshold = 6, double rate = .0015,
              double grace_days = 14, double maximum = .3, const Series &washes = {},
              double initial = 0, double window_hours = 24);
} // namespace pvlib::soiling
