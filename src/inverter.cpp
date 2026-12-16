// From pvlib-python 0.16.1 inverter.py and transformer.py. See LICENSE.pvlib.
#include <pvlib/inverter.hpp>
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
    // Center DC powers before fitting each quadratic.
    std::array<double, 3> voltage, dc, start, curvature;
    int idx = 0;
    for (auto level : {"Vmin", "Vnom", "Vmax"}) {
        double n = 0, v = 0, mx = 0, my = 0;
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
        double xx = 0, xxx = 0, xxxx = 0, xy = 0, xxy = 0;
        for (auto &row : rows)
            if (row.level == level) {
                double x = row.dc - mx, y = row.ac - my;
                xx += x * x;
                xxx += x * x * x;
                xxxx += x * x * x * x;
                xy += x * y;
                xxy += x * x * y;
            }
        double det = xx * (xxxx - xx * xx / n) - xxx * xxx;
        if (!(det > 0))
            throw std::invalid_argument("Singular inverter data");
        double a = (xx * xxy - xxx * xy) / det, b = (xy - a * xxx) / xx;
        auto root = [&](double power) {
            double c = my - a * xx / n - power;
            return mx - 2 * c / (b + std::sqrt(b * b - 4 * a * c));
        };
        dc[idx] = root(rating);
        start[idx] = root(0);
        curvature[idx] = a;
        ++idx;
    }
    auto fit = [&](const std::array<double, 3> &y) {
        double sum = 0, squares = 0, sy = 0, cross = 0;
        for (int i = 0; i < 3; ++i) {
            double x = voltage[i] - voltage[1];
            sum += x;
            squares += x * x;
            sy += y[i];
            cross += x * y[i];
        }
        double det = 3 * squares - sum * sum;
        if (!(det > 0))
            throw std::invalid_argument("Need distinct voltages");
        double slope = (3 * cross - sum * sy) / det, offset = (sy - slope * sum) / 3;
        return std::pair<double, double>{offset, slope / offset};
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
