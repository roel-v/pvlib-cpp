#include "least_squares.hpp"
// From pvlib-python 0.16.1 ivtools/utils.py and ivtools/sde.py. See LICENSE.pvlib.
#include <pvlib/ivtools.hpp>
#include <boost/math/tools/rational.hpp>
#include <algorithm>
#include <stdexcept>
#include <numeric>
namespace pvlib::ivtools {
Curve rectify_iv_curve(const Values &v, const Values &i, std::optional<int> decimals) {
    if (v.size() != i.size())
        throw std::invalid_argument("Expected paired curve values");
    std::map<double, Values> groups;
    double scale = std::pow(10., decimals.value_or(0));
    for (size_t j = 0; j < v.size(); ++j)
        if (v[j] >= 0 && i[j] >= 0)
            groups[decimals ? std::nearbyint(v[j] * scale) / scale : v[j]].push_back(i[j]);
    Curve result;
    for (auto &[x, y] : groups) {
        std::sort(y.rbegin(), y.rend());
        result.voltage.push_back(x);
        result.current.push_back(std::accumulate(y.begin(), y.end(), 0.) / y.size());
    }
    return result;
}
namespace {
double poly(const Values &p, double x) {
    return boost::math::tools::evaluate_polynomial(p.data(), x, p.size());
}
Values derivative(const Values &p) {
    Values q;
    for (size_t i = 1; i < p.size(); ++i)
        q.push_back(i * p[i]);
    return q;
}
// Derivative roots split the scaled interval into monotone segments.
Values real_roots(const Values &p) {
    if (p.size() < 2)
        return {};
    Values edges = real_roots(derivative(p)), roots;
    edges.push_back(1);
    double last = -1;
    for (double end : edges) {
        double a = last, b = end;
        last = end;
        double fa = poly(p, a), fb = poly(p, b);
        if (fb == 0 && b < 1)
            roots.push_back(b);
        if (!(fa * fb < 0))
            continue;
        for (int k = 0; k < 60; ++k) {
            double m = std::midpoint(a, b);
            if (poly(p, m) * fa > 0)
                a = m;
            else
                b = m;
        }
        roots.push_back(std::midpoint(a, b));
    }
    return roots;
}
size_t peak(const Values &v, const Values &i) {
    size_t best = 0;
    for (size_t j = 1; j < v.size(); ++j)
        if (v[j] * i[j] > v[best] * i[best])
            best = j;
    return best;
}
} // namespace
Astm astm_e1036(const Values &v, const Values &i, Pair il, Pair vl, int nv, int ni, int order) {
    if (v.empty() || i.size() != v.size() || order < 2 || size_t(order) >= v.size() || nv < 2 ||
        ni < 2)
        throw std::invalid_argument("Invalid ASTM fit");
    auto nearest = [](const Values &x) {
        std::vector<size_t> index(x.size());
        std::iota(index.begin(), index.end(), 0);
        std::stable_sort(index.begin(), index.end(),
                         [&](size_t a, size_t b) { return std::abs(x[a]) < std::abs(x[b]); });
        return index;
    };
    auto near_i = nearest(i), near_v = nearest(v);
    double voc = v[near_i[0]], isc = i[near_v[0]];
    auto intercept = [](const Values &x, const Values &y, const auto &indices, size_t count) {
        count = std::min(count, x.size());
        Matrix a(count, 2);
        Values b(count);
        for (size_t r = 0; r < count; ++r) {
            size_t j = indices[r];
            a.row(r) << 1, x[j];
            b[r] = y[j];
        }
        return least_squares(a, b)[0];
    };
    bool fit_i = std::abs(v[near_v[0]]) > voc * .005;
    if (std::abs(i[near_i[0]]) > isc * .001)
        voc = intercept(i, v, near_i, nv);
    if (fit_i)
        isc = intercept(v, i, near_v, ni);
    auto best = peak(v, i);
    Values x, y;
    for (size_t j = 0; j < v.size(); ++j)
        if (i[j] >= il[0] * i[best] && i[j] <= il[1] * i[best] && v[j] >= vl[0] * v[best] &&
            v[j] <= vl[1] * v[best]) {
            x.push_back(v[j]);
            y.push_back(v[j] * i[j]);
        }
    if (x.empty())
        throw std::runtime_error("Empty fit domain");
    auto [lo, hi] = std::minmax_element(x.begin(), x.end());
    double mid = std::midpoint(*lo, *hi), scale = (*hi - *lo) / 2;
    Matrix a(x.size(), order + 1);
    a.col(0).setOnes();
    for (size_t j = 0; j < x.size(); ++j) {
        const double z = (x[j] - mid) / scale;
        for (int k = 1; k <= order; ++k)
            a(j, k) = a(j, k - 1) * z;
    }
    auto p = least_squares(a, y);
    auto roots = real_roots(derivative(p));
    if (roots.empty())
        throw std::runtime_error("No interior maximum");
    double r = *std::max_element(roots.begin(), roots.end(),
                                 [&](double l, double h) { return poly(p, l) < poly(p, h); });
    double vm = mid + r * scale, pm = poly(p, r);
    return {voc, isc, vm, pm / vm, pm, pm / (voc * isc), p, {*lo, *hi}};
}
pvsystem::Diode fit_sandia_simple(const Values &v, const Values &i, std::optional<double> oc,
                                  std::optional<double> sc, std::optional<Pair> mp, double vlim,
                                  double ilim) {
    if (v.size() < 3 || v.size() != i.size() || !std::is_sorted(v.begin(), v.end()))
        throw std::runtime_error("Expected ordered IV pairs");
    double voc = oc.value_or(v.back()), isc = sc.value_or(i.front());
    size_t j = peak(v, i);
    double vm = mp ? (*mp)[0] : v[j], im = mp ? (*mp)[1] : i[j];
    double b0 = 0, b1 = 0;
    size_t start = std::lower_bound(v.begin(), v.end(), vlim * voc) - v.begin();
    Matrix line(v.size(), 2);
    line.col(0).setOnes();
    line.col(1) = Eigen::Map<const Eigen::VectorXd>(v.data(), v.size());
    // Remove the current offset before fitting a nearly horizontal IV segment.
    // The reciprocal of its slope determines the shunt resistance.
    Values relative(i.size());
    std::transform(i.begin(), i.end(), relative.begin(), [&](double x) { return x - i.front(); });
    for (size_t n = std::max<size_t>(start, 2); n < v.size(); ++n) {
        auto coef = least_squares(line.topRows(n), std::span{relative}.first(n));
        if (coef[1] < 0) {
            b0 = coef[0] + i.front();
            b1 = -coef[1];
            break;
        }
    }
    if (!(b1 > 0))
        throw std::runtime_error("Expected negative initial slope");
    Matrix a(v.size(), 3);
    Values y;
    for (size_t r = 0; r < v.size(); ++r) {
        double diff = b0 - b1 * v[r] - i[r];
        if (diff > ilim * isc) {
            a.row(y.size()) << 1, v[r], i[r];
            y.push_back(std::log(diff));
        }
    }
    auto coef = least_squares(a.topRows(y.size()), y);
    double thermal = 1 / coef[1], rs = coef[2] / coef[1], g = b1 / (1 - rs * b1),
           il = (1 + g * rs) * b0;
    auto sat = [&](double x, double y) {
        return (il - y - g * (x + rs * y)) / std::expm1((x + rs * y) / thermal);
    };
    double m = sat(vm, im), o = sat(voc, 0);
    if (std::isnan(m) || std::isnan(o) || (m <= 0 && o <= 0))
        throw std::runtime_error("Undetermined saturation current");
    return {il, m > 0 && o > 0 ? (m + o) / 2 : std::max(m, o), rs, 1 / g, thermal};
}

// IEC 61853 extraction from pvlib-python 0.16.1 ivtools/sdm/pvsyst.py.
PvsystFit fit_pvsyst_iec61853_sandia_2025(const std::vector<OperatingPoint> &data, double cells,
                                          double eg, std::optional<double> alpha,
                                          std::optional<double> beta, std::optional<double> series,
                                          double coefficient, double min_flux, double flux_tol,
                                          double temp_tol) {
    Matrix temp(data.size(), 2), voltage(data.size(), 4);
    Values isc, vm, voc;
    double ref = 0;
    int count = 0;
    for (auto &d : data) {
        if (std::abs(d.irradiance - 1000) <= flux_tol) {
            temp.row(isc.size()) << 1, d.cell - 25;
            isc.push_back(d.i_sc);
            vm.push_back(d.v_mp);
            if (std::abs(d.cell - 25) <= temp_tol) {
                ++count;
                ref = d.i_sc;
            }
        }
        voltage.row(voc.size()) << 1, d.i_mp, std::log(d.i_mp), d.v_mp;
        voc.push_back(d.v_oc);
    }
    if (data.empty() || (!alpha && count != 1))
        throw std::invalid_argument("Need one STC current");
    auto tempco = [&](const Values &y) {
        auto c = least_squares(temp.topRows(y.size()), y);
        return c[1] / c[0];
    };
    if (!alpha)
        alpha = tempco(isc) * ref;
    if (!beta)
        beta = tempco(vm);
    double rs = series ? *series : least_squares(voltage, voc)[1];
    Matrix x(data.size(), 2);
    Values y;
    for (auto &d : data)
        if (d.irradiance >= min_flux) {
            x.row(y.size()) << 1, std::exp(-5.5 * d.irradiance / 1000);
            y.push_back(d.v_mp / (1 + *beta * (d.cell - 25)) / (coefficient * (d.i_sc - d.i_mp)));
        }
    auto line = least_squares(x.topRows(y.size()), y);
    double sh0 = line[0] + line[1], decay = std::exp(-5.5),
           sh = line[0] * (1 - decay) + sh0 * decay;
    auto params = [&](const OperatingPoint &d, double gamma, double il, double i0) {
        return pvsystem::calcparams_pvsyst(d.irradiance, d.cell, *alpha, gamma, 0, il, i0, sh, sh0,
                                           rs, cells, 5.5, eg);
    };
    Matrix flux(data.size(), 1);
    y.clear();
    for (auto &d : data)
        if (std::abs(d.cell - 25) <= temp_tol) {
            auto p = params(d, 1, 1, 1);
            double den = d.i_sc * (1 + rs / p.rsh) - d.v_oc / p.rsh,
                   num = (d.i_sc - d.i_mp) * (1 + rs / p.rsh) - d.v_mp / p.rsh;
            flux(y.size(), 0) = p.a * std::log(num / den);
            y.push_back(d.v_mp + d.i_mp * rs - d.v_oc);
        }
    double gamma = least_squares(flux.topRows(y.size()), y)[0], total = 0;
    for (auto &d : data) {
        auto p = params(d, gamma, 1, 1);
        double sat = (d.i_sc * (1 + rs / p.rsh) - d.v_oc / p.rsh) / std::expm1(d.v_oc / p.a);
        total += std::log(sat) - std::log(p.i0);
    }
    double i0 = std::exp(total / data.size());
    y.clear();
    for (auto &d : data) {
        auto p = params(d, gamma, 1, i0);
        double il = d.i_sc + p.i0 * std::expm1(d.i_sc * rs / p.a) + d.i_sc * rs / p.rsh;
        flux(y.size(), 0) = d.irradiance / 1000;
        y.push_back(il - d.irradiance / 1000 * *alpha * (d.cell - 25));
    }
    double il = least_squares(flux, y)[0];
    y.clear();
    for (auto &d : data) {
        auto p = params(d, 1, il, i0);
        double t = d.cell + 273.15, v = d.v_mp + d.i_mp * rs;
        double num = 1.602176634e-19 * eg / 1.380649e-23 * (1 / 298.15 - 1 / t) + v / p.a;
        double den = std::log((p.il - d.i_mp - v / p.rsh) / i0) - 3 * std::log(t / 298.15);
        x.row(y.size()) << 1, d.cell - 25;
        y.push_back(num / den);
    }
    auto ideal = least_squares(x, y);
    return {*alpha, ideal[0], ideal[1], il, i0, sh, sh0, 5.5, rs, cells, eg};
}
} // namespace pvlib::ivtools
