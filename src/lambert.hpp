// From pvlib-python 0.16.1 ivtools/utils.py. See LICENSE.pvlib.
#pragma once
#include <cmath>
namespace pvlib::detail {
inline double positive_w(double x) {
    if (x > 100) {
        double l = std::log(x), w = l - std::log(l);
        for (int i = 0; i < 3; ++i)
            w = w * (1 - std::log(w) + l) / (1 + w);
        return w;
    }
    double t = std::log1p(x), w = t - std::log1p(t);
    for (int i = 0; i < 3; ++i) {
        double e = std::exp(w), r = w * e - x;
        w -= r * (w + 1) / (e * (w + 1) * (w + 1) - .5 * (w + 2) * r);
    }
    return w;
}
} // namespace pvlib::detail
