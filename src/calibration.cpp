// IAM objectives from pvlib-python 0.16.1 iam.py (LICENSE.pvlib).
// Bounded Powell and Brent algorithms follow SciPy 1.18.1 optimize/_optimize.py (LICENSE.scipy).
#include <pvlib/iam.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <numeric>
#include <stdexcept>
namespace pvlib::iam {
namespace {
using Point = std::array<double, 2>;
using Values = std::vector<double>;
struct Search {
    Point start, lo, hi;
};
double minimize(const Curve &f, double a, double b, double xtol) {
    if (a >= b)
        return a;
    const double g = (3 - std::sqrt(5.)) / 2;
    double x = a + g * (b - a), w = x, v = x, fx = f(x), fw = fx, fv = fx, d = 0, e = 0;
    for (int it = 0; it < 500; ++it) {
        double mid = std::midpoint(a, b), t = std::sqrt(2.2e-16) * std::abs(x) + xtol / 3;
        if (std::abs(x - mid) <= 2 * t - (b - a) / 2)
            return x;
        bool golden = true;
        if (std::abs(e) > t) {
            double r = (x - w) * (fx - fv), q = (x - v) * (fx - fw), p = (x - v) * q - (x - w) * r;
            q = 2 * (q - r);
            if (q > 0)
                p = -p;
            q = std::abs(q);
            double old = e;
            e = d;
            if (std::abs(p) < std::abs(.5 * q * old) && p > q * (a - x) && p < q * (b - x)) {
                d = p / q;
                golden = false;
                if (x + d - a < 2 * t || b - x - d < 2 * t)
                    d = mid >= x ? t : -t;
            }
        }
        if (golden) {
            e = x >= mid ? a - x : b - x;
            d = g * e;
        }
        double u = x + (d >= 0 ? 1 : -1) * std::max(std::abs(d), t), fu = f(u);
        if (fu <= fx) {
            if (u >= x)
                a = x;
            else
                b = x;
            v = w;
            fv = fw;
            w = x;
            fw = fx;
            x = u;
            fx = fu;
        } else {
            if (u < x)
                a = u;
            else
                b = u;
            if (fu <= fw || w == x) {
                v = w;
                fv = fw;
                w = u;
                fw = fu;
            } else if (fu <= fv || v == x || v == w) {
                v = u;
                fv = fu;
            }
        }
    }
    throw std::runtime_error("IAM line search failed");
}
Point step(Point x, Point d, double t) { return {x[0] + t * d[0], x[1] + t * d[1]}; }
Point limits(const Search &s, Point x, Point d) {
    double lo = -std::numeric_limits<double>::infinity(), hi = -lo;
    for (int i = 0; i < 2; ++i)
        if (d[i] != 0) {
            double a = (s.lo[i] - x[i]) / d[i], b = (s.hi[i] - x[i]) / d[i];
            lo = std::max(lo, std::min(a, b));
            hi = std::min(hi, std::max(a, b));
        }
    if (!std::isfinite(lo) || lo > hi)
        return {0, 0};
    return {lo, hi};
}
template <class F> Point powell(Search s, F objective, double tol) {
    if (!(tol > 0))
        throw std::invalid_argument("Invalid xtol");
    Point x = s.start, previous = x, dirs[2] = {{1, 0}, {0, 1}};
    double value = objective(x);
    auto line = [&](Point direction) {
        auto range = limits(s, x, direction);
        double t = minimize([&](double u) { return objective(step(x, direction, u)); }, range[0],
                            range[1], tol);
        x = step(x, direction, t);
        value = objective(x);
        return Point{direction[0] * t, direction[1] * t};
    };
    for (int it = 0; it < 2000; ++it) {
        double start = value, gain = 0;
        int best = 0;
        for (int j = 0; j < 2; ++j) {
            double before = value;
            line(dirs[j]);
            if (before - value > gain) {
                gain = before - value;
                best = j;
            }
        }
        if (2 * (start - value) <= 1e-4 * (std::abs(start) + std::abs(value)) + 1e-20)
            return x;
        Point d = {x[0] - previous[0], x[1] - previous[1]};
        previous = x;
        double next = objective(step(x, d, std::min(1., limits(s, x, d)[1])));
        double residual = start - value - gain;
        if (start > next && 2 * (start + next - 2 * value) * residual * residual <
                                gain * (start - next) * (start - next)) {
            Point moved = line(d);
            if (moved != Point{}) {
                dirs[best] = dirs[1];
                dirs[1] = moved;
            }
        }
    }
    throw std::runtime_error("IAM fit did not converge");
}
Parameters estimate(const Values &a, const Values &y, std::string_view target, Search search,
                    const Curve &weight, double tol) {
    if (a.empty() || a.size() != y.size())
        throw std::invalid_argument("Expected paired IAM data");
    if (target != "physical" && target != "ashrae" && target != "martin_ruiz")
        throw std::invalid_argument("Unknown target model");
    Values w;
    for (double angle : a)
        w.push_back((weight ? weight(angle) : 1 - tools::sind(angle)) *
                    (angle >= 0 && angle <= 90));
    auto cost = [&](Point p) {
        double total = 0;
        for (size_t i = 0; i < a.size(); ++i) {
            double v = target == "physical"
                           ? physical(a[i], std::max(p[0], p[1]), 4, std::min(p[0], p[1]))
                       : target == "ashrae" ? ashrae(a[i], p[0])
                                            : martin_ruiz(a[i], p[0]);
            total += std::abs(y[i] - (std::isnan(v) ? 0 : v)) * w[i];
        }
        if (!std::isfinite(total))
            throw std::runtime_error("Non-finite IAM objective");
        return total;
    };
    auto p = powell(search, cost, tol);
    Parameters out;
    if (target == "physical") {
        out.n = std::max(p[0], p[1]);
        out.K = 4;
        out.L = std::min(p[0], p[1]);
    } else if (target == "ashrae")
        out.b = p[0];
    else
        out.a_r = p[0];
    return out;
}
} // namespace
Parameters fit(const Values &a, const Values &y, std::string_view model, Curve weight, double tol) {
    Search s = {{.05, 0}, {1e-8, 0}, {1, 0}};
    if (model == "physical")
        s = {{.002, 1 + 1e-8}, {0, 1}, {.08, 2}};
    return estimate(a, y, model, s, weight, tol);
}
Parameters convert(std::string_view source, const Values &p, std::string_view target, Curve weight,
                   bool fix, double tol) {
    if ((source != "physical" && source != "ashrae" && source != "martin_ruiz") ||
        p.size() != (source == "physical" ? 3 : 1) || (source == "physical" && target == source))
        throw std::invalid_argument("Invalid IAM source or parameters");
    Values a, y;
    for (int i = 0; i <= 90; ++i) {
        a.push_back(i);
        y.push_back(source == "physical" ? physical(i, p[0], p[1], p[2])
                    : source == "ashrae" ? ashrae(i, p[0])
                                         : martin_ruiz(i, p[0]));
    }
    Search s = {{.001, 0}, {1e-4, 0}, {1, 0}};
    if (target == "physical") {
        if (source == "ashrae") {
            double n = tools::sind(tools::acosd(p[0] / (1 + p[0])));
            s = {{.002, fix ? n : 1}, {1e-6, fix ? n : .8}, {.08, fix ? n : 2}};
        } else if (p[0] > .22)
            s = {{1.1, .002}, {1.05, 1e-6}, {2, .08}};
        else
            s = {{.002, 1.1}, {1e-6, 1.05}, {.08, 2}};
    }
    return estimate(a, y, target, s, weight, tol);
}
} // namespace pvlib::iam
