#pragma once
#include <vector>
#include <pvlib/pvsystem.hpp>
#include <array>
#include <string_view>

namespace pvlib::pvarray {
// Effective flux W/m², cell or module temperature °C. Huld k values are power coefficients.
double pvefficiency_adr(double g, double t, double k_a, double k_d, double tc_d, double k_rs,
                        double k_rsh);
double huld(double g, double t, double pdc0, const std::array<double, 6> &k);
double huld(double g, double t, double pdc0, std::string_view cell_type,
            std::string_view version = "pvgis5");
pvsystem::Points batzelis(double g, double t, double v_mp, double i_mp, double v_oc, double i_sc,
                          double alpha_sc, double beta_voc);
} // namespace pvlib::pvarray
namespace pvlib::spectrum {
double spectral_factor_sapm(double absolute_airmass, const pvsystem::Module &module);
}

namespace pvlib::pvarray {
struct Adr {
    double k_a, k_d, tc_d, k_rs, k_rsh;
};
Adr fit_pvefficiency_adr(const std::vector<double> &effective, const std::vector<double> &cell,
                         const std::vector<double> &eta);
} // namespace pvlib::pvarray
