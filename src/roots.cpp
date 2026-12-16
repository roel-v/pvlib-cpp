#include <string>
// From pvlib-python 0.16.1 singlediode.py and pvsystem.py (LICENSE.pvlib).
// Elementwise search follows SciPy 1.18.1 optimize/_chandrupatla.py (LICENSE.scipy).
#include <pvlib/singlediode.hpp>
#include "lambert.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>
namespace {
constexpr double eps = std::numeric_limits<double>::epsilon(),
                 nan_result = std::numeric_limits<double>::quiet_NaN();
std::string lower(std::string_view method) {
    std::string name(method);
    for (char &c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}
template <class F> double bracket(F f, double hi, bool chand, int iterations) {
    double a = 0, b = hi, fa = f(a), fb = f(b);
    if (fa == 0)
        return a;
    if (fb == 0)
        return b;
    if (!(fa * fb < 0)) {
        if (chand)
            return nan_result;
        throw std::domain_error("Unbracketed diode root");
    }
    if (std::abs(fa) < std::abs(fb)) {
        std::swap(a, b);
        std::swap(fa, fb);
    }
    double c = a, fc = fa, d = c;
    bool bisected = true;
    for (int k = 0; k < iterations; ++k) {
        double tol = 4 * eps * std::abs(b) + (chand ? std::numeric_limits<double>::min() : 2e-12);
        if (fb == 0 || std::abs(b - a) <= tol)
            return b;
        double next;
        if (chand) {
            double t = .5, xi = (b - a) / (c - a), phi = (fb - fa) / (fc - fa);
            if (0 < xi && xi < 1 && 1 - std::sqrt(1 - xi) < phi && phi < std::sqrt(xi))
                t = fb / (fb - fa) * fc / (fc - fa) -
                    (c - b) / (a - b) * fb / (fc - fb) * fa / (fa - fc);
            double edge = std::min(.5, tol / (2 * std::abs(a - b)));
            next = b + std::clamp(t, edge, 1 - edge) * (a - b);
        } else {
            if (fa != fc && fb != fc)
                next = a * fb * fc / ((fa - fb) * (fa - fc)) +
                       b * fa * fc / ((fb - fa) * (fb - fc)) +
                       c * fa * fb / ((fc - fa) * (fc - fb));
            else
                next = b - fb * (b - a) / (fb - fa);
            double guard = (3 * a + b) / 4, prev = std::abs(bisected ? b - c : c - d);
            bisected = !(next > std::min(guard, b) && next < std::max(guard, b)) ||
                       std::abs(next - b) >= prev / 2 || prev < tol;
            if (bisected)
                next = (a + b) / 2;
        }
        double value = f(next);
        if (value == 0)
            return next;
        if (!std::isfinite(value))
            return nan_result;
        d = c;
        if (chand) {
            if (std::signbit(value) == std::signbit(fa)) {
                c = a;
                fc = fa;
                a = b;
                fa = fb;
            } else {
                c = b;
                fc = fb;
            }
            b = next;
            fb = value;
            if (std::abs(b - a) <= tol)
                return std::abs(fa) < std::abs(fb) ? a : b;
        } else {
            c = b;
            fc = fb;
            if (std::signbit(value) == std::signbit(fa)) {
                a = next;
                fa = value;
            } else {
                b = next;
                fb = value;
            }
            if (std::abs(fa) < std::abs(fb)) {
                std::swap(a, b);
                std::swap(fa, fb);
            }
        }
    }
    throw std::runtime_error("Diode root iteration limit");
}
} // namespace
namespace pvlib::singlediode {
namespace {
enum class Target { Voltage, Current, Power };
Bishop solve(Target target, double input, double il, double i0, double rs, double sh, double a,
             double loss, double built, double factor, double voltage, double exponent,
             std::string_view method, int iterations) {
    auto eval = [&](double v) {
        return bishop88(v, il, i0, rs, sh, a, loss, built, factor, voltage, exponent);
    };
    auto residual = [&](Bishop p) {
        return target == Target::Voltage   ? p.v - input
               : target == Target::Current ? p.i - input
                                           : p.dpdv;
    };
    auto name = lower(method);
    double voc = estimate_voc(il, i0, a), hi = voc < built ? voc : .9999 * built;
    if (name == "newton") {
        double x = target == Target::Voltage ? input : hi;
        for (int j = 0; j < iterations; ++j) {
            auto p = eval(x);
            double r = residual(p);
            if (r == 0)
                return p;
            double grad = target == Target::Voltage   ? p.dv
                          : target == Target::Current ? p.di
                                                      : p.d2p;
            if (grad == 0)
                throw std::runtime_error("Zero diode derivative");
            double next = x - r / grad;
            if (std::abs(next - x) <= 1e-6)
                return eval(next);
            x = next;
        }
        throw std::runtime_error("Newton iteration limit");
    }
    if (name != "chandrupatla" && name != "brentq")
        throw std::invalid_argument("Unknown diode solver");
    bool chand = name == "chandrupatla";
    return eval(
        bracket([&](double x) { return residual(eval(x)); }, chand ? voc : hi, chand, iterations));
}
} // namespace
double bishop88_i_from_v(double input, double il, double i0, double rs, double sh, double a,
                         double loss, double built, double factor, double voltage, double exponent,
                         std::string_view method, int iterations) {
    return solve(Target::Voltage, input, il, i0, rs, sh, a, loss, built, factor, voltage, exponent,
                 method, iterations)
        .i;
}
double bishop88_v_from_i(double input, double il, double i0, double rs, double sh, double a,
                         double loss, double built, double factor, double voltage, double exponent,
                         std::string_view method, int iterations) {
    return solve(Target::Current, input, il, i0, rs, sh, a, loss, built, factor, voltage, exponent,
                 method, iterations)
        .v;
}
Bishop bishop88_mpp(double il, double i0, double rs, double sh, double a, double loss, double built,
                    double factor, double voltage, double exponent, std::string_view method,
                    int iterations) {
    return solve(Target::Power, 0, il, i0, rs, sh, a, loss, built, factor, voltage, exponent,
                 method, iterations);
}
} // namespace pvlib::singlediode
namespace pvlib::pvsystem {
constexpr double inf = std::numeric_limits<double>::infinity();
double i_from_v(double v, double il, double i0, double rs, double sh, double a,
                std::string_view method) {
    if (lower(method) != "lambertw")
        return singlediode::bishop88_i_from_v(v, il, i0, rs, sh, a, 0, inf, 0, -5.5, 3.28, method);
    double g = 1 / sh;
    if (rs == 0)
        return il - i0 * std::expm1(v / a) - g * v;
    if (!(rs > 0))
        return nan_result;
    double b = rs * g + 1;
    double z = rs * i0 / (a * b) * std::exp((rs * (il + i0) + v) / (a * b));
    return (il + i0 - v * g) / b - a / rs * detail::positive_w(z);
}
double v_from_i(double i, double il, double i0, double rs, double sh, double a,
                std::string_view method) {
    if (lower(method) != "lambertw")
        return singlediode::bishop88_v_from_i(i, il, i0, rs, sh, a, 0, inf, 0, -5.5, 3.28, method);
    double g = 1 / sh;
    if (g == 0)
        return a * std::log1p((il - i) / i0) - i * rs;
    if (!(g > 0))
        return nan_result;
    double exponent = (-i + il + i0) / (g * a), z = i0 / (g * a) * std::exp(exponent);
    double w;
    if (std::isinf(z)) {
        double l = std::log(i0) - std::log(g) - std::log(a) + exponent;
        w = l - std::log(l);
        for (int j = 0; j < 3; ++j)
            w = w * (1 - std::log(w) + l) / (1 + w);
    } else
        w = detail::positive_w(z);
    return (il + i0 - i) / g - i * rs - a * w;
}
Mpp max_power_point(double il, double i0, double rs, double sh, double a, double loss, double built,
                    std::string_view method) {
    auto pt = singlediode::bishop88_mpp(il, i0, rs, sh, a, loss, built, 0, -5.5, 3.28, method);
    return {pt.i, pt.v, pt.p};
}
namespace {
template <class F> double minimize_power_loss(F loss, double voc) {
    if (voc == 0)
        return 0;
    struct Point {
        double x, y;
    };
    auto eval = [&](double v) { return Point{v, loss(v)}; };
    Point a = eval(-1), b = eval(.8 * voc), c = eval(voc);
    if (b.y > a.y || b.y > c.y)
        return nan_result;
    double last = c.x;
    for (int i = 0; i < 1000; ++i) {
        if (std::abs(c.x - b.x) < std::abs(b.x - a.x))
            std::swap(a, c);
        double left = b.x - a.x, right = c.x - b.x,
               tol = std::abs(b.x) * std::sqrt(eps) + std::numeric_limits<double>::min();
        if (std::abs(right) <= 2 * tol || a.y - 2 * b.y + c.y <= 0)
            return b.x;
        double h = left * (c.y - b.y), k = right * (a.y - b.y);
        double q = .5 * (h / (h + k) * (a.x - c.x) + b.x + c.x);
        double x = b.x + (2 - (.5 + .5 * std::sqrt(5.))) * right;
        if (std::abs(q - last) < .5 * std::abs(left))
            x = std::abs(q - b.x) <= tol ? b.x + std::copysign(tol, right) : q;
        last = q;
        auto p = eval(x);
        if (!std::isfinite(p.y))
            return nan_result;
        if ((x - b.x) * right > 0) {
            if (p.y > b.y)
                c = p;
            else {
                a = b;
                b = p;
            }
        } else {
            if (p.y > b.y)
                a = p;
            else {
                c = b;
                b = p;
            }
        }
    }
    return b.x;
}
} // namespace
Points singlediode(double il, double i0, double rs, double sh, double a, std::string_view method) {
    auto current = [&](double v) { return i_from_v(v, il, i0, rs, sh, a, method); };
    double voc = v_from_i(0, il, i0, rs, sh, a, method);
    Mpp mp;
    if (lower(method) == "lambertw") {
        if (voc < 0 && voc > -1e-12)
            voc = 0;
        double v = minimize_power_loss([&](double x) { return -x * current(x); }, voc),
               i = current(v);
        mp = {i, v, i * v};
    } else
        mp = max_power_point(il, i0, rs, sh, a, 0, inf, method);
    return {
        current(0), mp.i_mp, voc, mp.v_mp, mp.p_mp, current(voc / 2), current((voc + mp.v_mp) / 2)};
}
} // namespace pvlib::pvsystem
