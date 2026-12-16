// pvlib-python 0.16.1 spectrum/mismatch.py (LICENSE.pvlib)
#include <pvlib/spectrum.hpp>
#include <pvlib/atmosphere.hpp>
#include <algorithm>
#include <cmath>
#include <map>
namespace pvlib::spectrum {
namespace {
using Table = std::map<std::string, std::vector<double>>;
std::vector<double> select(const Table &table, std::optional<std::string> name,
                           const std::vector<double> &values, size_t size, bool fold) {
    if (name) {
        if (!values.empty())
            throw std::invalid_argument("Ambiguous coefficients");
        if (fold)
            for (char &x : *name)
                if (x >= 'A' && x <= 'Z')
                    x += 'a' - 'A';
        return table.at(*name);
    }
    if (values.size() != size)
        throw std::invalid_argument("Wrong number of coefficients");
    return values;
}
} // namespace
double spectral_factor_firstsolar(double pw, double am, std::optional<std::string> module_type,
                                  const std::vector<double> &coefficients, double min_pw,
                                  double max_pw, double min_am, double max_am) {
    static const Table table = {
        {"cdte", {0.86273, -0.038948, -0.012506, 0.098871, 0.084658, -0.0042948}},
        {"monosi", {0.85914, -0.02088, -0.0058853, 0.12029, 0.026814, -0.001781}},
        {"xsi", {0.85914, -0.02088, -0.0058853, 0.12029, 0.026814, -0.001781}},
        {"polysi", {0.8409, -0.027539, -0.0079224, 0.1357, 0.038024, -0.0021218}},
        {"multisi", {0.8409, -0.027539, -0.0079224, 0.1357, 0.038024, -0.0021218}},
        {"cigs", {0.85252, -0.022314, -0.0047216, 0.13666, 0.013342, -0.0008945}},
        {"asi", {1.12094, -0.04762, -0.0083627, -0.10443, 0.098382, -0.0033818}}};
    auto c = select(table, module_type, coefficients, 6, true);
    pw = std::max(pw, min_pw);
    if (pw > max_pw)
        return NAN;
    am = std::max(std::min(am, max_am), min_am);
    return c[0] + c[1] * am + c[2] * pw + c[3] * sqrt(am) + c[4] * sqrt(pw) + c[5] * am / sqrt(pw);
}
double spectral_factor_pvspec(double am, double kc, std::optional<std::string> module_type,
                              const std::vector<double> &coefficients) {
    static const Table table = {
        {"multisi", {0.9847, -0.05237, 0.03034}}, {"monosi", {0.9845, -0.05169, 0.03034}},
        {"fs4-2", {1.002, -0.07108, 0.02465}},    {"fs4-1", {0.9981, -0.05776, 0.02336}},
        {"cigs", {0.9791, -0.03904, 0.03096}},    {"asi", {1.051, -0.1033, 0.009838}}};
    auto c = select(table, module_type, coefficients, 3, true);
    return c[0] * pow(kc, c[1]) * pow(am, c[2]);
}
double spectral_factor_jrc(double am, double kc, std::optional<std::string> module_type,
                           const std::vector<double> &coefficients) {
    static const Table table = {
        {"multisi", {0.4942528735632184, 0.14597701149425288, 0.0010258620689655173}},
        {"cdte", {0.5591304347826087, 0.11304347826086955, 0.009391304347826087}}};
    auto c = select(table, module_type, coefficients, 3, true);
    return 1 + c[0] * (exp(-kc) - exp(-1.)) + c[1] * (kc - 1) + c[2] * (am - 1.5);
}
double spectral_factor_caballero(double pw, double am, double aod500,
                                 std::optional<std::string> module_type,
                                 const std::vector<double> &coefficients) {
    static const Table table = {
        {"cdte", {1.0044, 0.0095, -0.0037, 0.0002, 0.0, -0.0046, -0.0182, 0, 0.0095, 0.0068, 0, 1}},
        {"monosi",
         {0.9706, 0.0377, -0.0123, 0.0025, -0.0002, 0.0159, -0.0165, 0, -0.0016, -0.0027, 1, 0}},
        {"multisi",
         {0.9836, 0.0254, -0.0085, 0.0016, -0.0001, 0.0094, -0.0132, 0, -0.0002, -0.0011, 1, 0}},
        {"cigs",
         {0.9801, 0.0283, -0.0092, 0.0019, -0.0001, 0.0117, -0.0126, 0, -0.0011, -0.0019, 1, 0}},
        {"asi",
         {1.106, -0.0848, 0.0302, -0.0076, 0.0006, -0.1283, 0.0986, -0.0254, 0.0156, 0.0146, 1, 0}},
        {"perovskite",
         {1.0637, -0.0491, 0.018, -0.0047, 0.0004, -0.0773, 0.0583, -0.0159, 0.01251, 0.0109, 1,
          0}}};
    auto c = select(table, module_type, coefficients, 12, false);
    return c[0] + c[1] * am + c[2] * pow(am, 2) + c[3] * pow(am, 3) + c[4] * pow(am, 4) +
           (aod500 - .084) * (c[5] + c[10] * c[6] * am + c[11] * c[6] * log(am) + c[7] * am * am) +
           (pw - 1.4164) * (c[8] + c[9] * log(am));
}
double spectral_factor_polo(double pw, double am, double aod500, double aoi, double pressure,
                            std::optional<std::string> module_type,
                            const std::vector<double> &coefficients, double albedo) {
    static const Table table = {
        {"cdte", {-0.0009, 46.8, 49.2, -0.87, 0.00041, 0.053, 0.0021, -0.01, 1.01}},
        {"monosi", {0.0027, 10.34, 9.48, 0.31, 0.00077, 0.006, 0, -0.003, 1.0}},
        {"cigs", {0.0017, 2.33, 1.3, 0.11, 0.00098, -0.018, -0.0009, -0.0003, 1}},
        {"asi", {0.0024, 7.32, 7.09, -0.72, -0.0013, 0.089, 0.0056, -0.02, 1.014}}};
    auto c = select(table, module_type, coefficients, 9, false);
    double ratio = atmosphere::get_absolute_airmass(
                       atmosphere::get_relative_airmass(std::min(aoi, 90.)), pressure) /
                   am;
    double g = c[6] * pow(albedo / .2, 2) + c[7] * (albedo / .2) + c[8];
    return g * (c[0] * ratio + c[1] / (c[2] + pow(ratio, c[3])) + c[4] / aod500 + c[5] * sqrt(pw));
}
} // namespace pvlib::spectrum
