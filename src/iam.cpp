#include "spline.hpp"
// Adapted from pvlib-python 0.16.1 iam.py. See LICENSE.pvlib.
#include <pvlib/iam.hpp>
#include <pvlib/tools.hpp>
#include <boost/math/tools/rational.hpp>
#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace pvlib::iam {
using tools::cosd;
using tools::sind;
using tools::detail::pi;

double ashrae(double a, double b) {
    return std::abs(a) >= 90 ? 0 : std::max(1 - b * (1 / cosd(a) - 1), 0.);
}

double physical(double a, double n, double K, double L, std::optional<double> ar) {
    auto close = [](double x, double y) { return std::abs(x - y) <= 1e-8 + 1e-5 * std::abs(y); };
    const double m = ar && !close(*ar, 1) ? *ar : n;
    if (close(m, 1) && a >= 90)
        return 0;
    const double c = std::max(cosd(a), 0.);
    double s = 1 / m * std::sqrt(1 - c * c);
    double u = std::sqrt(1 - s * s);
    auto reflect = [](double x, double y) {
        double r = (x - y) / (x + y);
        return r * r;
    };
    const double rs = reflect(c, m * u), rp = reflect(u, m * c), r0 = reflect(1, m);
    double ts = 1 - rs, tp = 1 - rp, t0 = 1 - r0;
    if (!close(n, m)) {
        s *= m / n;
        const double v = std::sqrt(1 - s * s);
        auto transmit = [](double r, double q) { return (1 - q) / (1 - q * r); };
        ts *= transmit(rs, reflect(m * u, n * v));
        tp *= transmit(rp, reflect(m * v, n * u));
        t0 *= transmit(r0, reflect(m, n));
        u = v;
    }
    const double absorption = std::exp(-K * L / u);
    return (ts * absorption + tp * absorption) / 2 / (t0 * std::exp(-K * L));
}

double martin_ruiz(double a, double r) {
    if (r <= 0)
        throw std::invalid_argument("a_r must be positive");
    return std::abs(a) >= 90 ? 0 : std::expm1(-cosd(a) / r) / std::expm1(-1 / r);
}
double schlick(double a) { return std::abs(a) >= 90 ? 0 : 1 - std::pow(1 - cosd(a), 5); }
double sapm(double a, const std::array<double, 6> &b, std::optional<double> upper) {
    if (a < 0)
        return 0;
    const double value = std::max(boost::math::tools::evaluate_polynomial(b, a), 0.);
    return upper ? std::min(value, *upper) : value;
}
Diffuse martin_ruiz_diffuse(double tilt, double r, double c1, std::optional<double> c2) {
    if (tilt == 0)
        tilt = 1e-6;
    if (tilt == 180)
        tilt = 180 - 1e-6;
    const double beta = tilt * tools::detail::radians, s = std::sin(tilt < 90 ? beta : pi - beta),
                 c = std::cos(beta);
    auto term = [&](double x) {
        return -std::expm1(-(c1 + c2.value_or(.5 * r - .154) * x) * x / r);
    };
    return {term(s + (pi - beta - s) / (1 + c)), term(s + (beta - s) / (1 - c))};
}
Diffuse schlick_diffuse(double t) {
    const double c = cosd(t), s = sind(t);
    const double sky =
        2 / (pi * (1 + c)) *
        (30. / 7 * pi - 160. / 21 * (t * tools::detail::radians) - 10. / 3 * pi * c +
         160. / 21 * c * s - 5. / 3 * pi * c * std::pow(s, 2) + 20. / 7 * c * std::pow(s, 3) -
         5. / 16 * pi * c * std::pow(s, 4) + 16. / 105 * c * std::pow(s, 5));
    return {sky, t < 1e-6 ? 0 : 40 / (21 * (1 - c)) - (1 + c) / (1 - c) * sky};
}

namespace {
using detail::Spline;
using detail::Values;
} // namespace
double interp(double a, const Values &x, const Values &y, std::string_view method, bool norm) {
    int k = method == "cubic"                           ? 3
            : method == "quadratic"                     ? 2
            : method == "linear" || method == "slinear" ? 1
                                                        : 0;
    if (!k && method != "previous" && method != "next" && method != "nearest" &&
        method != "nearest-up" && method != "zero")
        throw std::invalid_argument("Unsupported interpolation");
    if (x.size() != y.size() || x.size() < size_t(std::max(k + 1, 2)))
        throw std::invalid_argument("Invalid reference size");
    for (size_t i = 0; i < x.size(); ++i)
        if (!std::isfinite(x[i]) || !std::isfinite(y[i]) || y[i] < 0 || (i && x[i] <= x[i - 1]))
            throw std::invalid_argument("Invalid reference data");
    std::optional<Spline> spline;
    if (k > 1)
        spline.emplace(x, y, k);
    auto evaluate = [&](double t) {
        if (k == 1) {
            // Continue the outer segments for extrapolation, including normalization at zero.
            auto right = std::lower_bound(x.begin() + 1, x.end() - 1, t) - x.begin();
            double fraction = (t - x[right - 1]) / (x[right] - x[right - 1]);
            return std::lerp(y[right - 1], y[right], fraction);
        }
        if (spline)
            return (*spline)(t);
        if ((method == "previous" && t < x.front()) || (method == "next" && t > x.back()))
            return std::numeric_limits<double>::quiet_NaN();
        if (t <= x.front())
            return y.front();
        if (t >= x.back())
            return y.back();
        const auto j = std::lower_bound(x.begin(), x.end(), t) - x.begin();
        if (t == x[j] || method == "next")
            return y[j];
        if (method == "previous" || method == "zero")
            return y[j - 1];
        const double mid = std::midpoint(x[j - 1], x[j]);
        return t > mid || (t == mid && method == "nearest-up") ? y[j] : y[j - 1];
    };
    if (std::isnan(a))
        return a;
    double result = std::max(evaluate(std::abs(a)), 0.);
    return norm ? result / evaluate(0) : result;
}

double marion_integrate(const Curve &fn, double tilt, std::string_view region, int n) {
    if (region != "sky" && region != "ground" && region != "horizon")
        throw std::invalid_argument("Unknown region");
    if (!n)
        n = region == "horizon" ? 1800 : 180;
    if (n < 0 || n > std::numeric_limits<int>::max() / 2)
        throw std::invalid_argument("Invalid resolution");
    if (!std::isfinite(tilt))
        return std::numeric_limits<double>::quiet_NaN();
    const double step = pi / n, c = cosd(tilt), s = sind(tilt);
    double num = 0, den = 0;
    for (int i = 0; i < n; ++i) {
        double phi = i * step;
        if (region == "ground" ? phi < pi / 2 : phi + step > pi / 2)
            continue;
        if (region == "horizon" && phi < 89.5 * pi / 180)
            continue;
        double area = step * (std::cos(phi) - std::cos(phi + step));
        double p = c * std::cos(phi + .5 * step), q = s * std::sin(phi + .5 * step);
        for (int j = 0; j < 2 * n; ++j) {
            double v = p + q * std::cos(j * step + .5 * step);
            double a = std::acos(v), w = a < pi / 2 ? v * area : 0;
            num += fn(a * tools::detail::degrees) * w;
            den += w;
        }
    }
    return den == 0 ? 0 : num / den;
}
Regions marion_diffuse(const Curve &fn, double t) {
    return {marion_integrate(fn, t, "sky"), marion_integrate(fn, t, "horizon"),
            marion_integrate(fn, t, "ground")};
}
Regions marion_diffuse(std::string_view model, double tilt, std::optional<double> p) {
    Curve fn;
    if (model == "ashrae")
        fn = [p](double a) { return ashrae(a, p.value_or(.05)); };
    else if (model == "physical")
        fn = [p](double a) { return physical(a, p.value_or(1.526)); };
    else if (model == "martin_ruiz")
        fn = [p](double a) { return martin_ruiz(a, p.value_or(.16)); };
    else if (model == "schlick")
        fn = schlick;
    else
        throw std::invalid_argument(
            "Unknown model or required parameters missing. Use a curve for SAPM");
    return marion_diffuse(fn, tilt);
}

} // namespace pvlib::iam
