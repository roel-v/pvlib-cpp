// From pvlib-python 0.16.1 pvsystem.py and singlediode.py. See LICENSE.pvlib.
#include <pvlib/singlediode.hpp>
#include "lambert.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace pvlib::pvsystem {
Diode calcparams_desoto(double g, double t, double alpha, double a, double il, double i0, double sh,
                        double rs, double eg, double de, double ref, double tr) {
    constexpr double k = 8.617333262145179e-5;
    t += 273.15;
    tr += 273.15;
    double gap = eg * (1 + de * (t - tr));
    return {g / ref * (il + alpha * (t - tr)),
            i0 * std::pow(t / tr, 3) * std::exp(eg / (k * tr) - gap / (k * t)), rs, sh * (ref / g),
            a * (t / tr)};
}
Diode calcparams_cec(double g, double t, double alpha, double a, double il, double i0, double sh,
                     double rs, double adjust, double eg, double de, double ref, double tr) {
    return calcparams_desoto(g, t, alpha * (1 - adjust / 100), a, il, i0, sh, rs, eg, de, ref, tr);
}
Diode calcparams_pvsyst(double g, double t, double alpha, double gamma, double mu, double il,
                        double i0, double sh, double sh0, double rs, double cells, double exponent,
                        double eg, double ref, double tr) {
    constexpr double k = 1.380649e-23, q = 1.602176634e-19;
    gamma += mu * (t - tr);
    t += 273.15;
    tr += 273.15;
    double base = std::max((sh - sh0 * std::exp(-exponent)) / -std::expm1(-exponent), 0.);
    return {g / ref * (il + alpha * (t - tr)),
            i0 * std::pow(t / tr, 3) * std::exp(q * eg / (k * gamma) * (1 / tr - 1 / t)), rs,
            base + (sh0 - base) * std::exp(-exponent * g / ref), gamma * k / q * cells * t};
}
} // namespace pvlib::pvsystem
namespace pvlib::singlediode {
double estimate_voc(double il, double i0, double a) { return a * std::log1p(il / i0); }
Bishop bishop88(double vd, double il, double i0, double rs, double sh, double a, double loss,
                double built, double factor, double voltage, double exponent) {
    double r = loss > 0 ? il * loss / (built - vd) : 0;
    double dr = loss > 0 ? r / (built - vd) : 0, d2r = loss > 0 ? 2 * dr / (built - vd) : 0;
    double g = 1 / sh, u = vd / a, z = 1 - vd / voltage;
    double power = std::pow(z, -exponent), p1 = std::pow(z, -exponent - 1),
           p2 = std::pow(z, -exponent - 2);
    double i = il - i0 * std::expm1(u) - vd * g - r - factor * vd * g * power, v = vd - i * rs;
    // Preserve upstream breakdown gradient convention.
    double gd = i0 * std::exp(u) / a;
    double di = -gd - g - dr - factor * g * (power - vd * exponent * p1);
    double dv = 1 - di * rs, slope = di / dv;
    double d2i = -gd / a - d2r - factor * g * (-exponent) * (2 * p1 + vd * (-exponent - 1) * p2);
    double d2v = -d2i * rs;
    return {i,  v,     i * v,         di,
            dv, slope, v * slope + i, dv * slope + v * (d2i / dv - di * d2v / (dv * dv)) + di};
}
pvsystem::Points batzelis(double il, double i0, double rs, double sh, double a) {
    if (!(il > 0))
        return {};
    double w = detail::positive_w(std::numbers::e * il / i0);
    double imp = il * (1 - 1 / w) - a * (w - 1) / sh;
    double vmp = a * (w - 1) - rs * imp;
    return {il / (rs / sh + 1), imp, a * std::log(il / i0), vmp, imp * vmp};
}
} // namespace pvlib::singlediode
