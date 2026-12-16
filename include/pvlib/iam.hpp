#pragma once
#include <array>
#include <functional>
#include <string_view>
#include <vector>
#include <limits>
#include <optional>

namespace pvlib::iam {
// Angles in degrees, dimensionless modifiers. K in 1/m, L in m.
double ashrae(double aoi, double b = .05);
double physical(double aoi, double n = 1.526, double K = 4, double L = .002,
                std::optional<double> n_ar = {});
double martin_ruiz(double aoi, double a_r = .16);
double schlick(double aoi);
double sapm(double aoi, const std::array<double, 6> &b0_to_b5, std::optional<double> upper = {});
struct Diffuse {
    double sky, ground;
};
Diffuse martin_ruiz_diffuse(double tilt, double a_r = .16, double c1 = .4244,
                            std::optional<double> c2 = {});
Diffuse schlick_diffuse(double tilt);

using Curve = std::function<double(double)>;
double interp(double aoi, const std::vector<double> &theta, const std::vector<double> &values,
              std::string_view method = "linear", bool normalize = true);
struct Regions {
    double sky, horizon, ground;
};
double marion_integrate(const Curve &curve, double tilt, std::string_view region, int num = 0);
Regions marion_diffuse(const Curve &curve, double tilt);
Regions marion_diffuse(std::string_view model, double tilt, std::optional<double> parameter = {});

// Only fields for the requested model are populated. Physical inputs ordered n,K,L.
struct Parameters {
    double b = 0, a_r = 0, n = 0, K = 0, L = 0;
};
Parameters fit(const std::vector<double> &angles, const std::vector<double> &measured,
               std::string_view model, Curve weight = {}, double xtol = 1e-4);
Parameters convert(std::string_view source, const std::vector<double> &params,
                   std::string_view target, Curve weight = {}, bool fix_n = true,
                   double xtol = 1e-4);
} // namespace pvlib::iam
