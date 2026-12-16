#pragma once
#include <cstddef>
#include <utility>
#include <limits>
#include <pvlib/pvsystem.hpp>
namespace pvlib::ivtools {
using Values = std::vector<double>;
using Pair = std::array<double, 2>;
struct Curve {
    Values voltage, current;
};
Curve rectify_iv_curve(const Values &voltage, const Values &current,
                       std::optional<int> decimals = {});
// mp_fit in ascending powers with selected voltage range mapped to [-1,1].
struct Astm {
    double voc, isc, vmp, imp, pmp, ff;
    Values mp_fit;
    Pair domain;
};
Astm astm_e1036(const Values &v, const Values &i, Pair imax = {.75, 1.15}, Pair vmax = {.75, 1.15},
                int voc_points = 3, int isc_points = 3, int order = 4);
pvsystem::Diode fit_sandia_simple(const Values &v, const Values &i, std::optional<double> voc = {},
                                  std::optional<double> isc = {}, std::optional<Pair> mp = {},
                                  double vlim = .2, double ilim = .1);

struct Reference {
    double I_L_ref, I_o_ref, R_s, R_sh_ref, a_ref, alpha_sc, EgRef = 1.121, dEgdT = -.0002677,
                                                             irrad_ref = 1000, temp_ref = 25;
};
Reference fit_desoto(double vm, double im, double voc, double isc, double alpha, double beta,
                     double cells, double eg = 1.121, double de = -.0002677, double tr = 25,
                     double irrad = 1000, std::optional<pvsystem::Diode> initial = {});
Reference fit_desoto_batzelis(double vm, double im, double voc, double isc, double alpha,
                              double beta);
double pvsyst_temperature_coeff(double alpha, double gamma, double mu, double il, double i0,
                                double sh, double sh0, double rs, double cells,
                                double exponent = 5.5, double eg = 1.121, double ref = 1000,
                                double tr = 25);

struct OperatingPoint {
    double irradiance, cell, i_sc, v_oc, i_mp, v_mp;
};
struct PvsystFit {
    double alpha_sc, gamma_ref, mu_gamma, I_L_ref, I_o_ref, R_sh_ref, R_sh_0, R_sh_exp, R_s,
        cells_in_series, EgRef;
};
PvsystFit fit_pvsyst_iec61853_sandia_2025(const std::vector<OperatingPoint> &data, double cells,
                                          double eg = 1.121, std::optional<double> alpha = {},
                                          std::optional<double> beta_mp = {},
                                          std::optional<double> series = {},
                                          double coefficient = .12, double min_flux = 0,
                                          double flux_tolerance = 20,
                                          double temperature_tolerance = 1);

struct Sweep {
    OperatingPoint point;
    Curve curve;
};
struct MultiFit {
    double I_L_ref, I_o_ref, EgRef, R_sh_ref, R_s, cells_in_series;
    double R_sh_0 = 0, R_sh_exp = 0, gamma_ref = 0, mu_gamma = 0, a_ref = 0, dEgdT = 0;
    Values iph, io, rsh, rs;
    std::vector<bool> u;
};
MultiFit fit_desoto_sandia(const std::vector<Sweep> &data, double cells, double alpha_sc,
                           double beta_voc, int maxiter = 5, double eps1 = .001);
MultiFit fit_pvsyst_sandia(const std::vector<Sweep> &data, double cells, double alpha_sc,
                           double beta_voc = 0, int maxiter = 5, double eps1 = .001);
} // namespace pvlib::ivtools
