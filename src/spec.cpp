// From pvlib-python 0.16.1 ivtools/sdm/desoto.py and pvsyst.py. See LICENSE.pvlib.
#include <pvlib/ivtools.hpp>
#include <pvlib/singlediode.hpp>
#include "lambert.hpp"
#include <algorithm>
#include <stdexcept>
namespace pvlib::ivtools {
Reference fit_desoto_batzelis(double vm, double im, double voc, double isc, double alpha,
                              double beta) {
    double d = (1 - beta / voc * 298.15) / (50.1 - alpha / isc * 298.15);
    double w = detail::positive_w(std::exp(1 / d + 1)), a = d * voc;
    double rs = (a * (w - 1) - vm) / im, sh = a * (w - 1) / (isc * (1 - 1 / w) - im);
    double il = (1 + rs / sh) * isc;
    return {il, il * std::exp(-1 / d), rs, sh, a, alpha};
}
double pvsyst_temperature_coeff(double alpha, double gamma, double mu, double il, double i0,
                                double sh, double sh0, double rs, double cells, double exponent,
                                double eg, double ref, double tr) {
    auto power = [&](double t) {
        auto p = pvsystem::calcparams_pvsyst(ref, t, alpha, gamma, mu, il, i0, sh, sh0, rs, cells,
                                             exponent, eg, ref, tr);
        return singlediode::bishop88_mpp(p.il, p.i0, p.rs, p.rsh, p.a).p;
    };
    double h = std::pow(std::numeric_limits<double>::epsilon(), 1. / 3);
    return (power(tr + h) - power(tr - h)) / 2 / h / power(tr);
}
Reference fit_desoto(double vm, double im, double voc, double isc, double alpha, double beta,
                     double cells, double eg, double de, double tr, double irrad,
                     std::optional<pvsystem::Diode> initial) {
    constexpr double k = 8.617333262145179e-5;
    double temp = tr + 273.15, thermal = 1.5 * k * temp * cells,
           sat = isc * std::exp(-voc / thermal);
    pvsystem::Diode start = initial.value_or(pvsystem::Diode{
        isc, sat, (thermal * std::log1p((isc - im) / sat) - vm) / im, 100, thermal});
    using Vector = std::array<double, 5>;
    // Scale the physical saturation current by its initial estimate.
    Vector x = {start.il, 1., start.rs, 1 / start.rsh, start.a};
    auto residual = [&](Vector y) {
        auto [il, ratio, rs, g, a] = y;
        double i0 = ratio * start.i0, vd = vm + im * rs, sl = i0 / a * std::exp(vd / a) + g;
        double t2 = temp + 2, v2 = voc + 2 * beta;
        double i2 =
            i0 * std::pow(t2 / temp, 3) * std::exp((eg / temp - eg * (1 + 2 * de) / t2) / k);
        return Vector{isc - il + i0 * std::expm1(isc * rs / a) + isc * rs * g,
                      -il + i0 * std::expm1(voc / a) + voc * g,
                      im - il + i0 * std::expm1(vd / a) + vd * g, im - vm * sl / (1 + rs * sl),
                      -il - 2 * alpha + i2 * std::expm1(v2 / (a * t2 / temp)) + v2 * g};
    };
    auto norm = [](Vector r) {
        double sum = 0;
        for (double v : r)
            sum += v * v;
        return sum;
    };
    for (int iteration = 0; iteration < 500; ++iteration) {
        Vector r = residual(x);
        double cost = norm(r);
        if (cost < 1e-22)
            return {x[0], x[1] * start.i0, x[2], 1 / x[3], x[4], alpha, eg, de, irrad, tr};
        std::array<Vector, 5> j{};
        for (int col = 0; col < 5; ++col) {
            double h = 1e-6 * (col == 1 ? std::abs(x[col]) : std::max(1., std::abs(x[col])));
            auto u = x, v = x;
            u[col] += h;
            v[col] -= h;
            auto plus = residual(u), minus = residual(v);
            for (int row = 0; row < 5; ++row)
                j[row][col] = (plus[row] - minus[row]) / (2 * h);
        }
        for (int col = 0; col < 5; ++col) {
            int pivot = col;
            for (int row = col + 1; row < 5; ++row)
                if (std::abs(j[row][col]) > std::abs(j[pivot][col]))
                    pivot = row;
            std::swap(j[pivot], j[col]);
            std::swap(r[pivot], r[col]);
            if (!(std::abs(j[col][col]) > 0))
                throw std::runtime_error("Singular De Soto Jacobian");
            for (int row = 0; row < 5; ++row)
                if (row != col) {
                    double factor = j[row][col] / j[col][col];
                    for (int k2 = col; k2 < 5; ++k2)
                        j[row][k2] -= factor * j[col][k2];
                    r[row] -= factor * r[col];
                }
        }
        bool improved = false;
        for (double scale = 1; scale > 1e-8; scale *= .5) {
            Vector next = x;
            for (int i = 0; i < 5; ++i)
                next[i] -= scale * r[i] / j[i][i];
            if (norm(residual(next)) < cost) {
                x = next;
                improved = true;
                break;
            }
        }
        if (!improved)
            break;
    }
    throw std::runtime_error("De Soto parameter estimation failed");
}
} // namespace pvlib::ivtools
