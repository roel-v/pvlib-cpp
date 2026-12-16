#pragma once
#include <optional>
#include <array>
namespace pvlib::shading {
// Angles in degrees, lengths in a common unit, slant height as a fraction.
double ground_angle(double tilt, double gcr, double slant_height);
double masking_angle(double tilt, double gcr, double slant_height);
double masking_angle_passias(double tilt, double gcr);
double sky_diffuse_passias(double mask);
double projected_solar_zenith_angle(double zenith, double azimuth, double axis_tilt,
                                    double axis_azimuth);
double shaded_fraction1d(double zenith, double azimuth, double axis_azimuth, double rotation,
                         double width, double pitch, double axis_tilt = 0, double offset = 0,
                         double slope = 0, std::optional<double> shading_rotation = {});
double direct_martinez(double poa, double direct, double fraction, double shaded_blocks,
                       double total_blocks);
} // namespace pvlib::shading
namespace pvlib::tracking {
struct Orientation {
    double surface_tilt, surface_azimuth;
};
struct Tracking {
    double tracker_theta, aoi, surface_azimuth, surface_tilt;
};
double calc_axis_tilt(double slope_azimuth, double slope_tilt, double axis_azimuth);
double calc_cross_axis_tilt(double slope_azimuth, double slope_tilt, double axis_azimuth,
                            double axis_tilt);
Orientation calc_surface_orientation(double theta, double axis_tilt = 0, double axis_azimuth = 0);
Tracking singleaxis(double apparent_zenith, double solar_azimuth, double axis_tilt = 0,
                    double axis_azimuth = 0, double max_angle = 90, bool backtrack = true,
                    double gcr = 2. / 7, double cross_axis_tilt = 0);
Tracking singleaxis(double apparent_zenith, double solar_azimuth, double axis_tilt,
                    double axis_azimuth, std::array<double, 2> limits, bool backtrack = true,
                    double gcr = 2. / 7, double cross_axis_tilt = 0);
} // namespace pvlib::tracking
