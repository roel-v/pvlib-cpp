#pragma once
#include <string>
#include <functional>
#include <variant>
#include <array>
#include <string_view>
#include <optional>
#include <vector>
namespace pvlib::bifacial {
// Signed rotation in degrees. x is fractional position, ground coordinates in pitches.
double vf_ground_sky_2d(double rotation, double gcr, double x, double pitch, double height,
                        int max_rows = 10);
double vf_ground_sky_2d_integ(double rotation, double gcr, double height, double pitch,
                              int max_rows = 10, double g0 = 0, double g1 = 1);
double vf_row_ground_2d(double tilt, double gcr, double x);
double vf_row_sky_2d(double tilt, double gcr, double x);
double vf_row_sky_2d_integ(double tilt, double gcr, double x0 = 0, double x1 = 1);
double vf_row_ground_2d_integ(double tilt, double gcr, std::optional<double> height = {},
                              std::optional<double> pitch = {}, double x0 = 0, double x1 = 1,
                              int max_rows = 20, double g0 = 0, double g1 = 1);
double power_mismatch_deline(double rmad, const std::vector<double> &coefficients = {0, .142, 3.2},
                             std::optional<double> fill_factor = {}, double reference = .79);

struct Side {
    double poa_global, poa_direct, poa_diffuse, poa_sky_diffuse, poa_ground_diffuse,
        shaded_fraction;
};
struct Row {
    double poa_front, poa_front_direct, poa_front_diffuse, poa_front_sky_diffuse,
        poa_front_ground_diffuse, shaded_fraction_front, poa_back, poa_back_direct,
        poa_back_diffuse, poa_back_sky_diffuse, poa_back_ground_diffuse, shaded_fraction_back;
};
namespace infinite_sheds {
struct Output : Row {
    double poa_global;
};
Side get_irradiance_poa(double tilt, double facing, double zenith, double azimuth, double gcr,
                        double height, double pitch, double ghi, double dhi, double dni,
                        double albedo, std::string_view model = "isotropic",
                        std::optional<double> extra = {}, double iam = 1);
Output get_irradiance(double tilt, double facing, double zenith, double azimuth, double gcr,
                      double height, double pitch, double ghi, double dhi, double dni,
                      double albedo, std::string_view model = "isotropic",
                      std::optional<double> extra = {}, double front = 1, double back = 1,
                      double bifaciality = .8, double shade = -.02, double transmission = 0);
} // namespace infinite_sheds
namespace ants2d {
struct Ground {
    double ground_direct, ground_diffuse;
};
struct Result {
    std::vector<Row> rows;
    std::vector<Ground> ground;
};
using Segments = std::variant<int, std::vector<std::array<double, 2>>>;
Result get_irradiance(double rotation, double axis_azimuth, double zenith, double azimuth,
                      double gcr, double height, double pitch, double ghi, double dhi, double dni,
                      double albedo, std::string_view model = "perez",
                      std::optional<double> extra = {}, std::optional<double> airmass = {},
                      Segments rows = 1, Segments ground = 10, double axis_tilt = 0,
                      double slope = 0, std::optional<int> max_rows = {});
// One reflectance per ground segment in segment order.
Result get_irradiance(double rotation, double axis_azimuth, double zenith, double azimuth,
                      double gcr, double height, double pitch, double ghi, double dhi, double dni,
                      const std::vector<double> &albedo, std::string_view model = "perez",
                      std::optional<double> extra = {}, std::optional<double> airmass = {},
                      Segments rows = 1, Segments ground = 10, double axis_tilt = 0,
                      double slope = 0, std::optional<int> max_rows = {});
// Angles in degrees, lengths in metres, irradiance in W/m² and albedo as a fraction.
struct IrradianceInput {
    double rotation, axis_azimuth, zenith, azimuth, gcr, height, pitch, ghi, dhi, dni;
    std::variant<double, std::vector<double>> albedo;
    std::string model = "perez";
    std::optional<double> extra, airmass;
    Segments rows = 1, ground = 10;
    double axis_tilt = 0, slope = 0;
    std::optional<int> max_rows;
};
inline Result irradiance_from(const IrradianceInput &p) {
    return std::visit([&](const auto &albedo) {
        return get_irradiance(p.rotation, p.axis_azimuth, p.zenith, p.azimuth, p.gcr, p.height,
                              p.pitch, p.ghi, p.dhi, p.dni, albedo, p.model, p.extra, p.airmass,
                              p.rows, p.ground, p.axis_tilt, p.slope, p.max_rows);
    }, p.albedo);
}
} // namespace ants2d

struct Sample {
    std::string timestamp;
    double solar_azimuth, solar_zenith, surface_azimuth, surface_tilt, dni, dhi, albedo;
};
struct Array {
    double axis_azimuth, gcr, height, width;
    int rows = 3, observed = 1;
    double rho_front = .03, rho_back = .05, horizon = 15;
};
struct Flux {
    double front, back, absorbed_front, absorbed_back;
};
// Transport receives a complete text request and returns tools/solarfactors_engine.py output.
using Engine = std::function<std::string(const std::string &)>;
std::vector<Flux> pvfactors_timeseries(const std::vector<Sample> &data, const Array &array,
                                       const Engine &engine);
} // namespace pvlib::bifacial
