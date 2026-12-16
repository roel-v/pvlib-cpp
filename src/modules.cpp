#include "lambert.hpp"
// Adapted from pvlib-python 0.16.1 pvarray.py, pvsystem.py, spectrum/mismatch.py
// and ivtools/utils.py. See LICENSE.pvlib.
#include <pvlib/pvarray.hpp>
#include <pvlib/iam.hpp>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <stdexcept>
namespace pvlib::pvarray {
double pvefficiency_adr(double g, double t, double a, double d, double tc, double rs, double sh) {
    double s = g / 1000, v = std::log(s / std::pow(10, d + (t - 25) * tc) + 1) /
                             std::log(1 / std::pow(10, d) + 1);
    return a * ((1 + rs + sh) * v - rs * s - sh * v * v);
}
double huld(double g, double t, double p, const std::array<double, 6> &k) {
    g /= 1000;
    t -= 25;
    double l = g > 0 ? std::log(g) : 0;
    return g * (p + k[0] * l + k[1] * l * l + k[2] * t + k[3] * t * l + k[4] * t * l * l +
                k[5] * t * t);
}
double huld(double g, double t, double p, std::string_view type, std::string_view version) {
    auto lower = [](std::string_view s) {
        std::string v(s);
        for (auto &c : v)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return v;
    };
    static const std::map<std::string, std::array<double, 6>> table{
        {"pvgis5:csi", {-.017237, -.040465, -.004702, .000149, .00017, .000005}},
        {"pvgis5:cis", {-.005554, -.038724, -.003723, -.000905, -.001256, .000001}},
        {"pvgis5:cdte", {-.046689, -.072844, -.002262, .000276, .000159, -.000006}},
        {"pvgis6:csi", {-.006756, -.016444, -.003015, -.000045, -.000043, 0}},
        {"pvgis6:cis", {-.011001, -.029734, -.002887, .000217, -.000163, 0}},
        {"pvgis6:cdte", {-.020644, -.035136, -.003406, .000073, -.000141, .000002}}};
    auto i = table.find(lower(version) + ":" + lower(type));
    if (i == table.end())
        throw std::invalid_argument("Unknown PVGIS version or technology");
    auto k = i->second;
    for (double &x : k)
        x *= p;
    return huld(g, t, p, k);
}
pvsystem::Points batzelis(double g, double t, double vm, double im, double vo, double is, double a,
                          double b) {
    a /= is;
    b /= vo;
    g /= 1000;
    constexpr double ref = 298.15;
    double dt = t - 25, ratio = (t + 273.15) / ref;
    double l =
        std::isfinite(g) ? (g > 0 ? std::log(g) : -9e9) : std::numeric_limits<double>::quiet_NaN();
    double d = (1 - b * ref) / (50.1 - a * ref), w = detail::positive_w(std::exp(1 / d + 1));
    double ai = a + (b - 1 / ref) / (w - 1),
           bv = vo / vm * (b / (1 + d) + (d * (w - 1) - 1 / (1 + d)) / ref);
    double e0 = d / (1 + d) * (vo / vm), e1 = d * (w - 1) * (vo / vm) - 1;
    double isc = g * is * (1 + a * dt), voc = std::max(vo * (1 + d * ratio * l + b * dt), 0.);
    double imp = g * im * (1 + ai * dt),
           vmp = std::max(vm * (1 + e0 * ratio * l + e1 * (1 - g) + bv * dt), 0.);
    return {isc, imp, voc, vmp, vmp * imp};
}
} // namespace pvlib::pvarray
namespace pvlib::spectrum {
double spectral_factor_sapm(double am, const pvsystem::Module &m) {
    double f = m.at("A4");
    for (int i = 3; i >= 0; --i)
        f = f * am + m.at("A" + std::to_string(i));
    return std::max(0., f);
}
} // namespace pvlib::spectrum
namespace pvlib::pvsystem {
double sapm_effective_irradiance(double direct, double diffuse, double am, double a,
                                 const Module &m) {
    std::array<double, 6> b;
    for (int i = 0; i < 6; ++i)
        b[i] = m.at("B" + std::to_string(i));
    return spectrum::spectral_factor_sapm(am, m) *
           (direct * iam::sapm(a, b) + m.at("FD") * diffuse);
}
Points sapm(double g, double t, const Module &m, double ref, double flux) {
    double e = g / flux, dt = t - ref, n = m.at("Cells_in_Series");
    double delta = m.at("N") * 1.380649e-23 * (t + 273.15) / 1.602176634e-19;
    double l = std::log(e), a = 1 + m.at("Aisc") * dt, b = 1 + m.at("Aimp") * dt;
    Points out{};
    out.i_sc = m.at("Isco") * e * a;
    out.i_mp = m.at("Impo") * (m.at("C0") * e + m.at("C1") * (e * e)) * b;
    out.v_oc =
        std::max(m.at("Voco") + n * delta * l + (m.at("Bvoco") + m.at("Mbvoc") * (1 - e)) * dt, 0.);
    out.v_mp = std::max(m.at("Vmpo") + m.at("C2") * n * delta * l +
                            m.at("C3") * n * std::pow(delta * l, 2) +
                            (m.at("Bvmpo") + m.at("Mbvmp") * (1 - e)) * dt,
                        0.);
    out.p_mp = out.i_mp * out.v_mp;
    if (m.count("IXO") && m.count("C4") && m.count("C5"))
        out.i_x = m.at("IXO") * (m.at("C4") * e + m.at("C5") * (e * e)) * a;
    if (m.count("IXXO") && m.count("C6") && m.count("C7"))
        out.i_xx = m.at("IXXO") * (m.at("C6") * e + m.at("C7") * (e * e)) * b;
    return out;
}
Points scale_voltage_current_power(Points p, double voltage, double current) {
    p.v_mp *= voltage;
    p.v_oc *= voltage;
    p.i_mp *= current;
    p.i_sc *= current;
    p.i_x *= current;
    p.i_xx *= current;
    p.p_mp *= voltage * current;
    return p;
}
} // namespace pvlib::pvsystem
