#pragma once
#include <array>
#include <vector>
#include <pvlib/pvlib.hpp>
#include <optional>
#include <limits>
namespace pvlib::temperature {
// Irradiance and infrared flux W/m², air and cell °C, wind m/s.
double sapm_module(double poa, double air, double wind, double a, double b);
double sapm_cell_from_module(double module, double poa, double deltaT, double reference = 1000);
double sapm_cell(double poa, double air, double wind, double a, double b, double deltaT,
                 double reference = 1000);
double faiman(double poa, double air, double wind = 1, double u0 = 25, double u1 = 6.84);
double faiman_rad(double poa, double air, double wind = 1, std::optional<double> ir_down = {},
                  double u0 = 25, double u1 = 6.84, double sky_view = 1, double emissivity = .88);
double ross(double poa, double air, std::optional<double> noct = {}, std::optional<double> k = {});
// Standoff in inches, height in stories.
double noct_sam(double poa, double air, double wind, double noct, double efficiency,
                std::optional<double> effective = {}, double tau_alpha = .9, int height = 1,
                double standoff = 4);
double generic_linear(double poa, double air, double wind, double u, double du, double efficiency,
                      double absorptance);
struct Linear {
    double u_const, du_wind, module_efficiency, absorptance;
};
struct Faiman {
    double u0, u1;
};
struct Pvsyst {
    double u_c, u_v, module_efficiency, alpha_absorption;
};
struct Noct {
    double noct, module_efficiency, transmittance_absorptance;
};
struct Sapm {
    double a, b;
};
class GenericLinearModel {
    double u = std::numeric_limits<double>::quiet_NaN(), du = u, eta, alpha;

  public:
    GenericLinearModel(double efficiency, double absorptance)
        : eta(efficiency), alpha(absorptance) {}
    double operator()(double poa, double air, double wind,
                      std::optional<double> efficiency = {}) const;
    Linear get_generic_linear() const { return {u, du, eta, alpha}; }
    GenericLinearModel &use_faiman(double u0, double u1);
    Faiman to_faiman() const;
    GenericLinearModel &use_pvsyst(double uc, double uv, std::optional<double> efficiency = {},
                                   std::optional<double> absorption = {});
    Pvsyst to_pvsyst() const;
    GenericLinearModel &use_noct_sam(double noct, std::optional<double> efficiency = {},
                                     std::optional<double> tau_alpha = {});
    Noct to_noct_sam() const;
    GenericLinearModel &use_sapm(double a, double b, double low = 1.4, double high = 5.4);
    Sapm to_sapm(double low = 1.4, double high = 5.4) const;
};

struct Weather {
    double seconds, poa, air, wind;
};
std::vector<double> fuentes(const std::vector<Weather> &samples, double noct_installed,
                            double module_height = 5, double wind_height = 9.144,
                            double emissivity = .84, double absorption = .83, double tilt = 30,
                            double width = .31579, double length = 1.2);
std::vector<double> prilliman(const std::vector<double> &cell, const std::vector<double> &wind,
                              double interval_minutes, double mass = 11.1,
                              std::array<double, 4> coefficients = {.0046, .00046, -.00023,
                                                                    -.000016});
} // namespace pvlib::temperature
