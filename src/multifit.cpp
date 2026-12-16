// From pvlib-python 0.16.1 ivtools/sdm, utils.py and sde.py. See LICENSE.pvlib.
#include "multifit.hpp"
#include "least_squares.hpp"
#include "lambert.hpp"
#include <algorithm>
#include <numeric>
namespace pvlib::ivtools {
namespace fit_detail {
constexpr double kq = 1.380649e-23 / 1.602176634e-19;
constexpr double missing = std::numeric_limits<double>::quiet_NaN();

static double mean(const Values &y) { return std::accumulate(y.begin(), y.end(), 0.) / y.size(); }

// Integrate the Schumaker quadratic spline, including any intermediate knots.
double shunt(const Curve &curve) {
    const auto &x = curve.voltage;
    const auto &y = curve.current;
    size_t n = x.size();
    if (n != y.size())
        throw std::invalid_argument("Voltage and current length");
    if (n < 6)
        throw std::invalid_argument("Need at least six distinct IV samples");
    Values slopes(n), d(n - 1);
    for (size_t j = 0; j + 1 < n; ++j)
        d[j] = (y[j + 1] - y[j]) / (x[j + 1] - x[j]);
    for (size_t j = 1; j + 1 < n; ++j)
        if (d[j - 1] * d[j] > 0)
            slopes[j] = d[j - 1] * d[j] / (.5 * d[j - 1] + .5 * d[j]);
    if (d.front() * (2 * d.front() - slopes[1]) > 0)
        slopes[0] = 2 * d.front() - slopes[1];
    if (d.back() * (2 * d.back() - slopes[n - 2]) > 0)
        slopes.back() = 2 * d.back() - slopes[n - 2];
    Matrix matrix(n, 6);
    Values cc;
    double area = 0;
    for (size_t j = 0; j < n; ++j) {
        double v = x[j], drop = y[0] - y[j];
        matrix.row(j) << 1, v, drop, v * drop, v * v, drop * drop;
        cc.push_back(y[0] * v - area);
        if (j + 1 == n)
            break;
        double h = x[j + 1] - v, l = slopes[j], r = slopes[j + 1];
        auto add = [&](double width, double value, double left, double right) {
            area += width * (value + width * (left * .5 + (right - left) / 6));
        };
        if (std::abs(l + r - 2 * d[j]) <=
            std::cbrt(std::numeric_limits<double>::epsilon()) + 1.e-5 * std::abs(2 * d[j]))
            add(h, y[j], l, r);
        else {
            double a = l - d[j], b = r - d[j];
            if (std::abs(a) <= std::numeric_limits<double>::epsilon())
                a = 0;
            if (std::abs(b) <= std::numeric_limits<double>::epsilon())
                b = 0;
            double split = a * b >= 0                  ? h / 2
                           : std::abs(a) > std::abs(b) ? h + a * h / (r - l)
                                                       : b * h / (r - l);
            double s = 2 * d[j] - r + (r - l) * split / h;
            add(split, y[j], l, s);
            // pvlib 0.16.1 scales the second quadratic by the full knot interval.
            add(h - split, y[j] + .5 * split * (l + s), s, s + (r - s) * (h - split) / h);
        }
    }
    return .5 / least_squares(matrix, cc)[4];
}
// Differentiate the local five-point Lagrange interpolant at the middle sample.
double derivative(const Curve &c, size_t j) {
    double value = 0;
    for (size_t a = j - 2; a <= j + 2; ++a) {
        if (a == j)
            continue;
        double w = 1 / (c.voltage[a] - c.voltage[j]);
        for (size_t b = j - 2; b <= j + 2; ++b)
            if (b != a && b != j)
                w *= (c.voltage[j] - c.voltage[b]) / (c.voltage[a] - c.voltage[b]);
        value += w * (c.current[a] - c.current[j]);
    }
    return value;
}
// Huber T regression with median absolute residual scale.
static Pair robust(const Values &x, const Values &y) {
    Values weights(x.size(), 1);
    Pair result{};
    double prev = missing;
    Matrix m(x.size(), 2);
    Values rhs(x.size()), res(x.size()), work(x.size());
    for (int it = 0; it < 50; ++it) {
        for (size_t j = 0; j < x.size(); ++j) {
            double w = std::sqrt(weights[j]);
            m.row(j) << w, w * x[j];
            rhs[j] = y[j] * w;
        }
        auto p = least_squares(m, rhs);
        result = {p[0], p[1]};
        double ss = 0;
        for (size_t j = 0; j < x.size(); ++j) {
            double r = std::abs(y[j] - p[0] - p[1] * x[j]);
            if (!std::isfinite(r))
                throw std::runtime_error("Nonfinite Huber residual");
            res[j] = r;
            ss += weights[j] * r * r;
        }
        work = res;
        size_t n = work.size();
        auto middle = work.begin() + n / 2;
        std::nth_element(work.begin(), middle, work.end());
        double lower = n % 2 ? *middle : *std::max_element(work.begin(), middle);
        double scale = .5 * (*middle + lower) / .6744897501960817;
        if (!scale || n <= 2)
            break;
        double dev = 0;
        for (size_t j = 0; j < n; ++j) {
            weights[j] = res[j] > 1.345 * scale ? 1.345 * scale / res[j] : 1;
            double z = res[j] * (n - 2) / ss;
            dev += z <= 1.345 ? .5 * z * z : 1.345 * (z - .6725);
        }
        if (std::abs(dev - prev) < 1e-8)
            break;
        prev = dev;
    }
    return result;
}

double phi(double im, double il, double io, double r, double a) {
    double ex = r * (il + io - im) / a, arg = r * io / a * std::exp(ex);
    if (std::isinf(arg)) {
        double logarg = std::log(r) + std::log(io) - std::log(a) + ex;
        double x = logarg;
        for (int i = 0; i < 3; ++i)
            x *= (1 - std::log(x) + logarg) / (1 + x);
        return x;
    }
    return arg > 0 ? detail::positive_w(arg) : missing;
}
double update_shunt(double vm, double im, double il, double io, double r, double a) {
    for (int step = 0; step < 500; ++step) {
        double z = phi(im, il, io, r, a);
        r = (1 + z) / z * ((il + io) * r / im - a * z / im - 2 * vm / im);
    }
    return r;
}
double update_current(double voc, double il, double &io, double rs, double r, double a) {
    double dv = pvsystem::v_from_i(0, il, io, rs, r, a) - voc;
    double diff = 2 * dv / (2 * a - dv);
    io *= 1 + diff;
    return diff;
}
static Pair fit_shunts(const Values &ee, const Values &r) {
    // Minimize the squared log residuals for the fixed 5.5 exponent.
    double ref = mean(r), zero = ref;
    constexpr double e = .004086771438464067;
    Matrix m(r.size(), 2);
    Values y(r.size());
    for (int it = 0; it < 60; ++it) {
        for (size_t j = 0; j < r.size(); ++j) {
            double a = (std::exp(-5.5 * ee[j] / 1000) - e) / (1 - e), b = 1 - a;
            double p = a * zero + b * ref;
            m.row(j) << a / p, b / p;
            y[j] = std::log(r[j] / p);
        }
        auto dx = least_squares(m, y);
        zero = std::clamp(zero + dx[0], 1., 1e7);
        ref = std::clamp(ref + dx[1], 1., 1e6);
        if (std::abs(dx[0]) + std::abs(dx[1]) < 1e-9)
            break;
    }
    return {zero, ref};
}
static MultiFit fit(const std::vector<Sweep> &data, double cells, double alpha, double beta, int maxiter,
             double eps, bool pv) {
    const size_t n = data.size();
    if (n < 5)
        throw std::invalid_argument("Need multiple temperatures and irradiances");
    MultiFit out{};
    out.cells_in_series = cells;
    auto &il = out.iph;
    auto &io = out.io;
    auto &rs = out.rs;
    auto &sh = out.rsh;
    auto &ok = out.u;
    il.resize(n, 1);
    io.resize(n, 1);
    rs.resize(n, 1);
    ok.resize(n);
    Values a(n), x, y;
    Matrix m(pv ? n : 0, 5);
    std::vector<Curve> curves;
    double xx = 0, xy = 0;
    for (auto &row : data) {
        auto &d = row.point;
        curves.push_back(rectify_iv_curve(row.curve.voltage, row.curve.current));
        double r = shunt(curves.back());
        sh.push_back(r);
        double t = d.cell + 273.15, dt = d.cell - 25, v = kq * t * cells;
        double g = d.irradiance / 1000;
        xx += g * g;
        xy += g * d.i_sc;
        if (pv) {
            double b = (1 / 298.15 - 1 / t) / kq, c = d.v_oc / v;
            m.row(y.size()) << 1, b, -b * dt, c, -c * dt;
            y.push_back(std::log(d.i_sc - d.v_oc / r) - 3 * std::log(t / 298.15));
        } else {
            x.push_back(v * std::log(g));
            y.push_back(d.v_oc - beta * dt);
        }
    }
    double ideal;
    if (pv) {
        auto z = least_squares(m, y);
        ideal = 1 / z[3];
        out.gamma_ref = ideal;
        out.mu_gamma = z[4] / (z[3] * z[3]);
        out.R_sh_exp = 5.5;
    } else {
        ideal = robust(x, y)[1];
        out.a_ref = ideal * cells * kq * 298.15;
        out.dEgdT = -.0002677;
    }
    if (!std::isfinite(ideal))
        throw std::runtime_error("Invalid diode ideality");
    for (size_t j = 0; j < n; ++j) {
        auto &d = data[j].point;
        a[j] = (ideal + out.mu_gamma * (d.cell - 25)) * (kq * (d.cell + 273.15) * cells);
    }
    auto filter = [&]() {
        for (size_t j = 0; j < n; ++j) {
            auto &d = data[j].point;
            ok[j] = rs[j] >= 0 && rs[j] <= sh[j] && io[j] > 0 &&
                    std::abs(xy / xx * d.irradiance / 1000 - d.i_sc) <= .05 * d.i_sc;
        }
    };
    auto adjust = [&]() {
        filter();
        for (int it = 0; it < 9; ++it) {
            double err = 0;
            for (size_t j = 0; j < n; ++j)
                if (ok[j]) {
                    double diff =
                        update_current(data[j].point.v_oc, il[j], io[j], rs[j], sh[j], a[j]);
                    err = std::max(err, std::abs(diff));
                }
            if (err <= 1e-8)
                break;
        }
        for (size_t j = 0; j < n; ++j) {
            double isc = data[j].point.i_sc;
            il[j] = isc + io[j] * std::expm1(rs[j] * isc / a[j]) + isc * rs[j] / sh[j];
        }
    };
    for (size_t j = 0; j < n; ++j) {
        auto &d = data[j].point;
        auto &c = curves[j];
        if (sh[j] > 0) {
            io[j] = (d.i_sc - d.v_oc / sh[j]) * std::exp(-d.v_oc / a[j]);
            Values estimates;
            bool any = false;
            for (size_t k = 2; k + 2 < c.voltage.size(); ++k) {
                double v = c.voltage[k];
                if (v <= .5 * d.v_oc || v >= .9 * d.v_oc)
                    continue;
                double tmp = -sh[j] * derivative(c, k) - 1;
                if (tmp > 0) {
                    any = true;
                    double r = a[j] / d.i_sc * (std::log(tmp * a[j] / (sh[j] * io[j])) - v / a[j]);
                    if (r > 0)
                        estimates.push_back(r);
                }
            }
            rs[j] = any ? mean(estimates) : 0;
            il[j] = d.i_sc + io[j] * std::expm1(d.i_sc / a[j]) + d.i_sc * rs[j] / sh[j];
        } else
            io[j] = il[j] = rs[j] = missing;
        adjust();
    }
    Values previous;
    for (int it = 0; it < maxiter; ++it) {
        for (size_t j = 0; j < n; ++j)
            if (ok[j]) {
                auto &d = data[j].point;
                double &r = sh[j];
                r = update_shunt(d.v_mp,d.i_mp,il[j],io[j],r,a[j]);
                double z = phi(d.i_mp, il[j], io[j], r, a[j]);
                rs[j] = (il[j] + io[j] - d.i_mp) * r / d.i_mp - a[j] * z / d.i_mp - d.v_mp / d.i_mp;
            }
        adjust();
        filter();
        std::array<Values, 3> errors;
        for (size_t j = 0; j < n; ++j)
            if (ok[j]) {
                auto &d = data[j].point;
                auto p = pvsystem::singlediode(il[j], io[j], rs[j], sh[j], a[j]);
                errors[0].push_back(p.i_mp / d.i_mp - 1);
                errors[1].push_back(p.v_mp / d.v_mp - 1);
                errors[2].push_back(p.p_mp / (d.v_mp * d.i_mp) - 1);
            }
        Values next;
        for (auto &err : errors) {
            if (err.size() < 2)
                throw std::runtime_error("Insufficient valid curves");
            double avg = mean(err), ss = 0, high = 0;
            for (double e : err) {
                ss += (e - avg) * (e - avg);
                high = std::max(std::abs(e), high);
            }
            next.insert(next.end(), {avg, std::sqrt(ss / (err.size() - 1)), high});
        }
        bool stop = !previous.empty();
        for (size_t k = 0; k < previous.size(); ++k)
            if (std::abs(next[k] / previous[k] - 1) >= eps)
                stop = false;
        if (stop)
            break;
        previous = next;
    }
    x.clear();
    y.clear();
    Values flux, r, photo, series;
    for (size_t j = 0; j < n; ++j)
        if (ok[j]) {
            auto &d = data[j].point;
            double dt = d.cell - 25, t = d.cell + 273.15;
            double inv = 1 / 298.15 - 1 / t;
            x.push_back(pv ? inv / kq / (ideal + dt * out.mu_gamma)
                           : (inv + out.dEgdT * dt / t) / kq);
            y.push_back(std::log(io[j]) - 3 * std::log(t / 298.15));
            photo.push_back(il[j] * (1000 / d.irradiance) - alpha * dt);
            if (d.irradiance > 400)
                series.push_back(rs[j]);
            if (pv || d.irradiance > 400) {
                flux.push_back(pv ? d.irradiance : 1000 / d.irradiance);
                r.push_back(sh[j]);
            }
        }
    auto logio = robust(x, y);
    out.I_o_ref = std::exp(logio[0]);
    out.EgRef = logio[1];
    out.I_L_ref = mean(photo);
    out.R_s = mean(series);
    if (pv) {
        auto params = fit_shunts(flux, r);
        out.R_sh_0 = params[0];
        out.R_sh_ref = params[1];
    } else
        out.R_sh_ref = robust(flux, r)[1];
    return out;
}
} // namespace
MultiFit fit_desoto_sandia(const std::vector<Sweep> &data, double cells, double alpha, double beta,
                           int limit, double eps) {
    return fit_detail::fit(data, cells, alpha, beta, limit, eps, false);
}
MultiFit fit_pvsyst_sandia(const std::vector<Sweep> &data, double cells, double alpha, double beta,
                           int limit, double eps) {
    return fit_detail::fit(data, cells, alpha, beta, limit, eps, true);
}
} // namespace pvlib::ivtools
