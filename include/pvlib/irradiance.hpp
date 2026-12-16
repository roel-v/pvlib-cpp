#pragma once
#include <vector>
#include <pvlib/pvlib.hpp>
#include <optional>
#include <string_view>

namespace pvlib::albedo {
// Solar elevation in degrees. Specify a named water condition or both coefficients.
double inland_water_dvoracek(double elevation, std::optional<std::string_view> condition = {},
                             std::optional<double> color = {},
                             std::optional<double> roughness = {});
} // namespace pvlib::albedo

namespace pvlib::irradiance {
// Angles in degrees, azimuth clockwise from north. Irradiances in W/m^2.
// Named surface overrides numeric albedo.
double get_ground_diffuse(double tilt, double ghi, double albedo, std::string_view surface);
double aoi(double tilt, double facing, double zenith, double azimuth);
double klucher(double tilt, double facing, double dhi, double ghi, double zenith, double azimuth);
// Provide a projection ratio or both solar angles. dni_extra must be positive.
double haydavies(double tilt, double facing, double dhi, double dni, double dni_extra,
                 std::optional<double> zenith = {}, std::optional<double> azimuth = {},
                 std::optional<double> projection_ratio = {});
double reindl(double tilt, double facing, double dhi, double dni, double ghi, double dni_extra,
              double zenith, double azimuth);
// Deprecated in pvlib-python 0.16.0.
double king(double tilt, double dhi, double ghi, double zenith);
double clearsky_index(double ghi, double ghi_clear, double max_clearsky_index = 2);
double clearness_index_zenith_independent(double kt, double airmass,
                                          double max_clearness_index = 2);
double diffuse_par_spitters(double daily_solar_zenith, double global_diffuse_fraction);
} // namespace pvlib::irradiance

namespace pvlib::irradiance {
// Scalar decomposition. Irradiance in W/m², day 1..366, zenith in degrees,
// pressure in Pa. Use nullopt pressure for relative air mass in DISC.
struct Disc {
    double dni, kt, airmass;
};
struct Components {
    double ghi, dni, dhi;
};
Disc disc(double ghi, double zenith, int day, std::optional<double> pressure = 101325,
          double min_cos_zenith = .065, double max_zenith = 87, double max_airmass = 12);
Erbs erbs_driesse(double ghi, double zenith, std::optional<int> day = {},
                  std::optional<double> dni_extra = {}, double min_cos_zenith = .065,
                  double max_zenith = 87);
Erbs orgill_hollands(double ghi, double zenith, int day, std::optional<double> dni_extra = {},
                     double min_cos_zenith = .065, double max_zenith = 87);
Erbs boland(double ghi, double zenith, int day, double a_coeff = 8.645, double b_coeff = .613,
            double min_cos_zenith = .065, double max_zenith = 87);
Erbs louche(double ghi, double zenith, int day, double max_zenith = 90);
Components campbell_norman(double zenith, double transmittance, double pressure = 101325,
                           double dni_extra = 1367);
double dni(double ghi, double dhi, double zenith, std::optional<double> dni_clear = {},
           double clearsky_tolerance = 1.1, double zero_threshold = 88,
           double limit_threshold = 80);
// Supply exactly two components. Invalid recovered DNI is NaN.
Components complete_irradiance(double zenith, std::optional<double> ghi = {},
                               std::optional<double> dhi = {}, std::optional<double> dni_value = {},
                               std::optional<double> dni_clear = {});
} // namespace pvlib::irradiance

namespace pvlib::irradiance {
// POA and component fluxes in W/m². Missing model terms are zero.
struct Sky {
    double poa_sky_diffuse, poa_isotropic, poa_circumsolar, poa_horizon;
};
double perez(double tilt, double facing, double dhi, double dni, double extra, double zenith,
             double azimuth, double airmass, std::string_view model = "allsitescomposite1990");
double perez_driesse(double tilt, double facing, double dhi, double dni, double extra,
                     double zenith, double azimuth, std::optional<double> airmass = {});
double get_sky_diffuse(double tilt, double facing, double zenith, double azimuth, double dni,
                       double ghi, double dhi, std::optional<double> extra = {},
                       std::optional<double> airmass = {}, std::string_view model = "isotropic",
                       std::string_view model_perez = "allsitescomposite1990");
Sky sky_components(double tilt, double facing, double zenith, double azimuth, double dni,
                   double ghi, double dhi, std::optional<double> extra = {},
                   std::optional<double> airmass = {}, std::string_view model = "isotropic",
                   std::string_view model_perez = "allsitescomposite1990");
Poa poa_components(double incidence, double dni, double sky, double ground);
// Extended overload requires both extra and air mass slots to keep the eight-argument
// numeric albedo call unambiguous. Pass nullopt for automatic air mass.
Poa get_total_irradiance(double tilt, double facing, double zenith, double azimuth, double dni,
                         double ghi, double dhi, std::optional<double> extra,
                         std::optional<double> airmass, double albedo = .25,
                         std::optional<std::string_view> surface = {},
                         std::string_view model = "isotropic",
                         std::string_view model_perez = "allsitescomposite1990");

// Ordered samples. Day is the UTC day of year, date is a unique local calendar date key.
// Irradiances in W/m², angles in degrees, pressure in Pa and dew point in °C.
double get_extra_radiation(double day, double solar_constant, std::string_view method,
                           int epoch_year = 2014, double delta_t = 67);
struct Inverse {
    double ghi;
    bool converged;
    int iterations;
};
Inverse ghi_from_poa_driesse_2024(double tilt, double facing, double zenith, double azimuth,
                                  double poa, double extra, std::optional<double> airmass = {},
                                  double albedo = .25, double xtol = .01);
struct Horizontal {
    int day;
    double ghi, zenith;
    std::optional<double> pressure = 101325, dew = {};
    double ghi_clear = 0, dni_clear = 0; // used only by dirindex
};
std::vector<double> dirint(const std::vector<Horizontal> &samples, bool delta = true,
                           double floor = .065, double cutoff = 87);
std::vector<double> dirindex(const std::vector<Horizontal> &samples, bool delta = true,
                             double floor = .065, double cutoff = 87);
struct Tilted {
    int date, day;
    double poa, incidence, zenith, azimuth, pressure = 101325;
    std::optional<double> dew = {};
    double albedo = .25;
};
struct TiltedResult {
    double ghi, dni, dhi;
    bool converged;
};
std::vector<TiltedResult> gti_dirint(const std::vector<Tilted> &samples, double tilt, double facing,
                                     bool delta = true, bool rear = true, int iterations = 30,
                                     std::string_view model = "perez",
                                     std::string_view perez_model = "allsitescomposite1990");
} // namespace pvlib::irradiance
