// From pvlib-python 0.16.1 inverter.py and transformer.py. See LICENSE.pvlib.
#include <pvlib/inverter.hpp>
#include "least_squares.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <stdexcept>
#include <limits>
namespace pvlib::inverter {
namespace {
double curve(double v, double p, const Sandia &m) {
    double d = v - m.Vdco, a = m.Pdco * (1 + m.C1 * d), b = m.Pso * (1 + m.C2 * d),
           c = m.C0 * (1 + m.C3 * d);
    return (m.Paco / (a - b) - c * (a - b)) * (p - b) + c * ((p - b) * (p - b));
}
double limits(double ac, double p, const Sandia &m) {
    return p < m.Pso ? -std::abs(m.Pnt) : std::min(ac, m.Paco);
}
} // namespace
double sandia(double v, double p, const Sandia &m) { return limits(curve(v, p, m), p, m); }
double sandia_multi(const std::vector<double> &v, const std::vector<double> &p, const Sandia &m) {
    if (v.size() != p.size())
        throw std::invalid_argument("Voltage and power counts differ");
    double total = std::accumulate(p.begin(), p.end(), 0.), ac = 0;
    if (total < m.Pso)
        return -std::abs(m.Pnt);
    for (size_t i = 0; i < p.size(); ++i)
        ac += p[i] / total * curve(v[i], total, m);
    return limits(ac, total, m);
}
double adr(double v, double p, const Adr &m, double tol) {
    if (v == 0)
        return -std::abs(m.Pnt);
    double hi = std::fmax(m.Vmax, std::fmax(m.Vdcmax, m.MPPTHi)) * (1 + tol),
           lo = std::fmax(m.Vmin, m.MPPTLow) * (1 - tol);
    if (v < lo || v > hi)
        return std::numeric_limits<double>::quiet_NaN();
    p /= m.Pnom;
    v /= m.Vnom;
    double loss = 0;
    int i = 0;
    for (double factor : {1., v - 1, 1 / v - 1})
        for (double power : {1., p, p * p})
            loss += m.ADRCoefficients[i++] * (power * factor);
    return std::min(std::max(m.Pnom * (p - loss), -std::abs(m.Pnt)), m.Pacmax);
}
double pvwatts(double p, double rating, double nominal, double ref) {
    double z = p / rating, eff = nominal / ref * (-.0162 * z - (p == 0 ? 0 : .0059 / z) + .9858);
    return std::max(std::min(eff * p, nominal * rating), 0.);
}
double pvwatts_multi(const std::vector<double> &powers, double rating, double nominal, double ref) {
    return pvwatts(std::accumulate(powers.begin(), powers.end(), 0.), rating, nominal, ref);
}
Sandia fit_sandia(const std::vector<Measurement> &rows, double rating, double night) {
    auto solve = [](const ivtools::Matrix &design, const std::vector<double> &response,
                    const char *error) {
        if (!std::all_of(response.begin(), response.end(), [](double x) { return std::isfinite(x); }))
            throw std::invalid_argument(error);
        try {
            return ivtools::least_squares(design, response);
        } catch (const std::runtime_error &) {
            throw std::invalid_argument(error);
        }
    };
    // Center DC powers before fitting each quadratic.
    std::array<double, 3> voltage, dc, start, curvature;
    int idx = 0;
    for (auto level : {"Vmin", "Vnom", "Vmax"}) {
        size_t n = 0;
        double v = 0, mx = 0, my = 0;
        for (auto &row : rows)
            if (row.level == level) {
                v += row.voltage;
                mx += row.dc;
                my += row.ac;
                ++n;
            }
        if (n < 3)
            throw std::invalid_argument("Need three powers at each voltage");
        voltage[idx] = v / n;
        mx /= n;
        my /= n;
        ivtools::Matrix design(n, 3);
        std::vector<double> response;
        response.reserve(n);
        for (auto &row : rows)
            if (row.level == level) {
                double x = row.dc - mx;
                design.row(response.size()) << 1., x, x * x;
                response.push_back(row.ac - my);
            }
        auto coefficients = solve(design, response, "Singular inverter data");
        double a = coefficients[2], b = coefficients[1];
        auto root = [&](double power) {
            double c = my + coefficients[0] - power;
            return mx - 2 * c / (b + std::sqrt(b * b - 4 * a * c));
        };
        dc[idx] = root(rating);
        start[idx] = root(0);
        curvature[idx] = a;
        ++idx;
    }
    ivtools::Matrix trend(3, 2);
    for (int i = 0; i < 3; ++i)
        trend.row(i) << 1., voltage[i] - voltage[1];
    auto fit = [&](const std::array<double, 3> &y) {
        auto line = solve(trend, {y.begin(), y.end()}, "Need distinct voltages");
        return std::pair<double, double>{line[0], line[1] / line[0]};
    };
    auto [pd, c1] = fit(dc);
    auto [ps, c2] = fit(start);
    auto [c0, c3] = fit(curvature);
    return {rating, pd, voltage[1], ps, c0, c1, c2, c3, night};
}
} // namespace pvlib::inverter
namespace pvlib::transformer {
double simple_efficiency(double input, double fixed, double load, double rating) {
    double c = fixed - input / rating;
    return 2 * c / (-1 - std::sqrt(1 - 4 * load * c)) * rating;
}
} // namespace pvlib::transformer
