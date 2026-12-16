#pragma once
#include <pvlib/ivtools.hpp>
#include <algorithm>
#include <stdexcept>
namespace pvlib::ivtools {
using Matrix = std::vector<Values>;
// Orthogonal triangularization using Givens rotations.
inline Values least_squares(Matrix a, Values b, size_t n) {
    if (a.size() < n)
        throw std::runtime_error("Insufficient independent samples");
    for (size_t j = 0; j < n; ++j) {
        for (size_t r = j + 1; r < a.size(); ++r) {
            double norm = std::hypot(a[j][j], a[r][j]);
            if (!norm)
                continue;
            double c = a[j][j] / norm, s = a[r][j] / norm;
            auto rotate = [=](double &x, double &y) {
                double z = x * c + y * s;
                y = y * c - x * s;
                x = z;
            };
            for (size_t k = j; k < n; ++k)
                rotate(a[j][k], a[r][k]);
            rotate(b[j], b[r]);
        }
        if (!(std::abs(a[j][j]) > 1e-14))
            throw std::runtime_error("Rank deficient fit");
    }
    b.resize(n);
    for (size_t j = n; j-- > 0;) {
        for (size_t k = j + 1; k < n; ++k)
            b[j] -= a[j][k] * b[k];
        b[j] /= a[j][j];
    }
    return b;
}
} // namespace pvlib::ivtools
