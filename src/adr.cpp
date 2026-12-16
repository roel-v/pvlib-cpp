// ADR defaults and objective from pvlib-python 0.16.1 pvarray.py. See LICENSE.pvlib.
// Local damped Gauss-Newton solver with analytic derivatives.
#include <pvlib/pvarray.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace pvlib::pvarray {
namespace {
using Row = std::array<double, 5>;
using Matrix = std::array<Row, 5>;
struct System {
    Matrix curvature{};
    Row gradient{};
    double cost = 0;
};
Row solve(Matrix m, Row b) {
    for (int i = 0; i < 5; ++i) {
        int k = i;
        for (int j = i + 1; j < 5; ++j)
            if (std::abs(m[j][i]) > std::abs(m[k][i]))
                k = j;
        std::swap(m[i], m[k]);
        std::swap(b[i], b[k]);
        if (m[i][i] == 0)
            throw std::runtime_error("Singular ADR fit");
        for (int j = i + 1; j < 5; ++j) {
            double ratio = m[j][i] / m[i][i];
            for (int r = i; r < 5; ++r)
                m[j][r] -= ratio * m[i][r];
            b[j] -= ratio * b[i];
        }
    }
    for (int i = 4; i >= 0; --i) {
        for (int j = i + 1; j < 5; ++j)
            b[i] -= m[i][j] * b[j];
        b[i] /= m[i][i];
    }
    return b;
}
} // namespace
Adr fit_pvefficiency_adr(const std::vector<double> &g, const std::vector<double> &t,
                         const std::vector<double> &eta) {
    if (g.empty() || g.size() != t.size() || g.size() != eta.size())
        throw std::invalid_argument("Expected paired ADR inputs");
    for (size_t i = 0; i < g.size(); ++i)
        if (!std::isfinite(g[i]) || g[i] < 0 || !std::isfinite(t[i]) || !std::isfinite(eta[i]))
            throw std::invalid_argument("Invalid ADR observation");
    const double peak = *std::max_element(eta.begin(), eta.end()), scale = .05 * peak;
    if (!(peak > 0))
        throw std::invalid_argument("Expected positive peak efficiency");
    const Row lower = {0, -12, -.1, 0, 0},
              upper = {std::numeric_limits<double>::infinity(), 0, .1, 1, 1},
              units = {peak, 10, .1, 1, 1};
    Row p = {peak, -6, 0, .001, .001};
    auto system = [&](Row x) {
        System sys;
        const auto [a, d, c, r, h] = x;
        const double ref = std::pow(10., -d), norm = std::log1p(ref), factor = std::log(10.) / norm;
        for (size_t i = 0; i < g.size(); ++i) {
            double s = g[i] / 1000, dt = t[i] - 25, u = s * std::pow(10., -d - dt * c),
                   v = std::log1p(u) / norm;
            double model = (1 + r + h) * v - r * s - h * v * v, residual = a * model - eta[i];
            double slope = a * (1 + r + h - 2 * h * v) * factor;
            Row jac = {model, slope * (v * ref / (1 + ref) - u / (1 + u)),
                       -slope * dt * u / (1 + u), a * (v - s), a * (v - v * v)};
            double weight = std::sqrt(1 + s * residual * residual / (scale * scale));
            sys.cost += s * residual * residual / (weight + 1);
            for (int j = 0; j < 5; ++j) {
                sys.gradient[j] += jac[j] * s * residual / weight;
                for (int k = 0; k < 5; ++k)
                    sys.curvature[j][k] += jac[j] * jac[k] * s / (weight * weight * weight);
            }
        }
        return sys;
    };
    auto state = system(p);
    double damping = 1e-5;
    for (int it = 0; it < 500; ++it) {
        auto m = state.curvature;
        Row b{};
        double optimality = 0;
        for (int j = 0; j < 5; ++j) {
            double grad = state.gradient[j];
            double dist = grad > 0 ? p[j] - lower[j] : upper[j] - p[j];
            bool finite = std::isfinite(dist);
            if (!finite)
                dist = 1;
            optimality = std::max(optimality, std::abs(grad) * dist);
            // Scale the curvature toward the active bound.
            double diag = finite ? (std::abs(grad) + damping / units[j]) / std::max(dist, 1e-14)
                                 : damping / (units[j] * units[j]);
            m[j][j] += diag;
            b[j] = -grad;
        }
        if (optimality < 1e-12)
            return {p[0], p[1], p[2], p[3], p[4]};
        auto dx = solve(m, b);
        Row trial = p;
        for (int j = 0; j < 5; ++j)
            trial[j] = std::clamp(p[j] + dx[j], lower[j], upper[j]);
        auto next = system(trial);
        if (next.cost < state.cost) {
            p = trial;
            state = next;
            damping = std::max(1e-15, damping * .25);
        } else {
            damping *= 10;
            if (damping > 1e10)
                break;
        }
    }
    throw std::runtime_error("ADR estimation did not converge");
}
} // namespace pvlib::pvarray
