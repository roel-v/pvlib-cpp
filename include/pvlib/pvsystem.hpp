#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string_view>
#include <pvlib/pvlib.hpp>
#include <optional>
#include <map>
#include <string>
#include <limits>
namespace pvlib::pvsystem {
// Extended overload. k is fractional and cap_adjustment applies above 1000 W/m².
double pvwatts_dc(double effective, double cell, double rating, double gamma, double reference,
                  std::optional<double> k, bool cap_adjustment = false);
// Loss arguments and result are percentages.
double pvwatts_losses(double soiling = 2, double shading = 3, double snow = 0, double mismatch = 2,
                      double wiring = 2, double connections = .5, double lid = 1.5,
                      double nameplate_rating = 1, double age = 0, double availability = 3);
struct LossPercentages {
    double soiling = 2, shading = 3, snow = 0, mismatch = 2, wiring = 2, connections = .5,
           lid = 1.5, nameplate_rating = 1, age = 0, availability = 3;
};
inline double pvwatts_losses_from(const LossPercentages &p) {
    return pvwatts_losses(p.soiling, p.shading, p.snow, p.mismatch, p.wiring, p.connections,
                          p.lid, p.nameplate_rating, p.age, p.availability);
}
double dc_ohms_from_percent(double vmp, double imp, double percent, double modules_per_string = 1,
                            double strings = 1);
double dc_ohmic_losses(double resistance, double current);
// Upstream parameter names. Missing optional currents are NaN.
using Module = std::map<std::string, double>;
struct Points {
    double i_sc, i_mp, v_oc, v_mp, p_mp;
    double i_x = std::numeric_limits<double>::quiet_NaN(),
           i_xx = std::numeric_limits<double>::quiet_NaN();
};
Points sapm(double effective, double cell, const Module &module, double temperature_ref = 25,
            double irradiance_ref = 1000);
Points scale_voltage_current_power(Points data, double voltage = 1, double current = 1);
double sapm_effective_irradiance(double direct, double diffuse, double absolute_airmass, double aoi,
                                 const Module &module);

// Ordered source ticks in a common time unit. Losses are fractions.
struct Loss {
    std::int64_t tick;
    double fraction;
};
std::vector<double> combine_loss_factors(const std::vector<std::int64_t> &ticks,
                                         const std::vector<std::vector<Loss>> &losses,
                                         std::string_view fill = "ffill");

struct Diode {
    double il, i0, rs, rsh, a;
};
Diode calcparams_desoto(double irradiance, double cell, double alpha_sc, double a_ref,
                        double il_ref, double i0_ref, double rsh_ref, double rs, double eg = 1.121,
                        double degdt = -.0002677, double reference = 1000, double temp_ref = 25);
Diode calcparams_cec(double irradiance, double cell, double alpha_sc, double a_ref, double il_ref,
                     double i0_ref, double rsh_ref, double rs, double adjust, double eg = 1.121,
                     double degdt = -.0002677, double reference = 1000, double temp_ref = 25);
Diode calcparams_pvsyst(double irradiance, double cell, double alpha_sc, double gamma_ref,
                        double mu_gamma, double il_ref, double i0_ref, double rsh_ref, double rsh0,
                        double rs, double cells, double exponent = 5.5, double eg = 1.121,
                        double reference = 1000, double temp_ref = 25);

double i_from_v(double voltage, double il, double i0, double rs, double rsh, double a,
                std::string_view method = "lambertw");
double v_from_i(double current, double il, double i0, double rs, double rsh, double a,
                std::string_view method = "lambertw");
Points singlediode(double il, double i0, double rs, double rsh, double a,
                   std::string_view method = "lambertw");
struct Mpp {
    double i_mp, v_mp, p_mp;
};
Mpp max_power_point(double il, double i0, double rs, double rsh, double a, double d2mutau = 0,
                    double ns_vbi = std::numeric_limits<double>::infinity(),
                    std::string_view method = "brentq");
} // namespace pvlib::pvsystem
