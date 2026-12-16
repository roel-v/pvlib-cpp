#pragma once
#include <string_view>
#include <pvlib/pvsystem.hpp>
#include <limits>
namespace pvlib::singlediode {
// Current A, voltage V, resistance ohms, power W. Derivatives follow bishop88.
struct Bishop {
    double i, v, p, di, dv, didv, dpdv, d2p;
};
double estimate_voc(double il, double i0, double a);
Bishop bishop88(double diode_voltage, double il, double i0, double rs, double rsh, double a,
                double d2mutau = 0, double ns_vbi = std::numeric_limits<double>::infinity(),
                double breakdown_factor = 0, double breakdown_voltage = -5.5,
                double breakdown_exp = 3.28);
pvsystem::Points batzelis(double il, double i0, double rs, double rsh, double a);

double bishop88_i_from_v(double voltage, double il, double i0, double rs, double rsh, double a,
                         double d2mutau = 0,
                         double ns_vbi = std::numeric_limits<double>::infinity(),
                         double breakdown_factor = 0, double breakdown_voltage = -5.5,
                         double breakdown_exp = 3.28, std::string_view method = "newton",
                         int max_iterations = 100);
double bishop88_v_from_i(double current, double il, double i0, double rs, double rsh, double a,
                         double d2mutau = 0,
                         double ns_vbi = std::numeric_limits<double>::infinity(),
                         double breakdown_factor = 0, double breakdown_voltage = -5.5,
                         double breakdown_exp = 3.28, std::string_view method = "newton",
                         int max_iterations = 100);
Bishop bishop88_mpp(double il, double i0, double rs, double rsh, double a, double d2mutau = 0,
                    double ns_vbi = std::numeric_limits<double>::infinity(),
                    double breakdown_factor = 0, double breakdown_voltage = -5.5,
                    double breakdown_exp = 3.28, std::string_view method = "newton",
                    int max_iterations = 100);
} // namespace pvlib::singlediode
