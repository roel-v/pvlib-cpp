// Adapted from pvlib-python 0.16.1 temperature.py and pvsystem.py. See LICENSE.pvlib.
#include <pvlib/temperature.hpp>
#include <pvlib/pvsystem.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace pvlib::temperature {
double sapm_module(double g, double t, double w, double a, double b) {
    return g * std::exp(a + b * w) + t;
}
double sapm_cell_from_module(double tm, double g, double dt, double ref) {
    return tm + g / ref * dt;
}
double sapm_cell(double g, double t, double w, double a, double b, double dt, double ref) {
    return sapm_cell_from_module(sapm_module(g, t, w, a, b), g, dt, ref);
}
double faiman(double g, double t, double w, double u, double v) { return t + g / (u + v * w); }
double faiman_rad(double g, double t, double w, std::optional<double> ir, double u, double v,
                  double sky, double e) {
    constexpr double sigma = 5.6703744191844314e-8;
    if (ir)
        g -= e * sky * (sigma * std::pow(t + 273.15, 4) - *ir);
    return faiman(g, t, w, u, v);
}
double ross(double g, double t, std::optional<double> noct, std::optional<double> k) {
    if (bool(noct) == bool(k))
        throw std::invalid_argument("Provide exactly one of noct or k");
    return t + (k ? *k * g : (*noct - 20) / 80 * g * .1);
}
double noct_sam(double g, double t, double w, double noct, double eta,
                std::optional<double> effective, double tau, int height, double x) {
    if (height != 1 && height != 2)
        throw std::invalid_argument("Array height must be one or two");
    const double adjust = !(x > 0)   ? 0
                          : x < .5   ? 18
                          : x < 1.5  ? 11
                          : x < 2.5  ? 6
                          : x <= 3.5 ? 2
                                     : 0;
    const double wind = (height == 1 ? .51 : .61) * w;
    if (effective)
        tau *= *effective / g;
    return t + g / 800 * (noct + adjust - 20) * (1 - eta / tau) * (9.5 / (5.7 + 3.8 * wind));
}
double generic_linear(double g, double t, double w, double u, double du, double eta, double alpha) {
    return faiman(g * (alpha - eta), t, w, u, du);
}
double GenericLinearModel::operator()(double g, double t, double w, std::optional<double> e) const {
    return generic_linear(g, t, w, u, du, e.value_or(eta), alpha);
}
GenericLinearModel &GenericLinearModel::use_faiman(double a, double b) {
    u = a * (alpha - eta);
    du = b * (alpha - eta);
    return *this;
}
Faiman GenericLinearModel::to_faiman() const { return {u / (alpha - eta), du / (alpha - eta)}; }
GenericLinearModel &GenericLinearModel::use_pvsyst(double a, double b, std::optional<double> e,
                                                   std::optional<double> absorb) {
    eta = e.value_or(eta);
    alpha = absorb.value_or(alpha);
    double ratio = (alpha - eta) / (alpha * (1 - eta));
    u = a * ratio;
    du = b * ratio;
    return *this;
}
Pvsyst GenericLinearModel::to_pvsyst() const {
    double ratio = (alpha - eta) / (alpha * (1 - eta));
    return {u / ratio, du / ratio, eta, alpha};
}
GenericLinearModel &GenericLinearModel::use_noct_sam(double noct, std::optional<double> e,
                                                     std::optional<double> tau) {
    eta = e.value_or(eta);
    alpha = tau.value_or(alpha);
    double h = 800 * alpha / (noct - 20);
    u = h * .6;
    du = h * .4 * .51;
    return *this;
}
Noct GenericLinearModel::to_noct_sam() const {
    return {20 + 800 * alpha / (u + du / .51), eta, alpha};
}
GenericLinearModel &GenericLinearModel::use_sapm(double a, double b, double l, double h) {
    double x = 1 / std::exp(a + b * l), y = 1 / std::exp(a + b * h), slope = (y - x) / (h - l);
    return use_faiman(x - slope * l, slope);
}
Sapm GenericLinearModel::to_sapm(double l, double h) const {
    auto f = to_faiman();
    double x = std::log(f.u0 + f.u1 * l), y = std::log(f.u0 + f.u1 * h), b = -(y - x) / (h - l);
    return {-(x + b * l), b};
}
} // namespace pvlib::temperature

namespace pvlib::pvsystem {
double pvwatts_dc(double g, double t, double rating, double gamma, double ref,
                  std::optional<double> k, bool cap) {
    double power = pvwatts_dc(g, t, rating, gamma, ref);
    if (!k)
        return power;
    double err = g <= 200 ? *k * (1 - std::pow(1 - g / 200, 4)) : *k * (1000 - g) / 800;
    if (cap && g >= 1000)
        err = 0;
    return std::max(power - rating * err, 0.);
}
double pvwatts_losses(double soiling, double shading, double snow, double mismatch, double wiring,
                      double connections, double lid, double nameplate, double age,
                      double availability) {
    double product = 1;
    for (double x :
         {soiling, shading, snow, mismatch, wiring, connections, lid, nameplate, age, availability})
        product *= 1 - x / 100;
    return (1 - product) * 100;
}
double dc_ohms_from_percent(double v, double i, double percent, double modules, double strings) {
    return percent / 100 * (modules * v / (strings * i));
}
double dc_ohmic_losses(double r, double i) { return r * i * i; }
} // namespace pvlib::pvsystem
