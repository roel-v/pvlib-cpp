#pragma once
#include <array>
#include <vector>
#include <algorithm>
namespace pvlib::detail {
using Values = std::vector<double>;
// Not-a-knot interpolant. Only k+1 basis functions overlap a query.
class Spline {
    int k, n;
    Values knots, coef;
    int span(double t) const {
        if (t <= knots[k])
            return k;
        return int(std::upper_bound(knots.begin() + k, knots.begin() + n, t) - knots.begin()) - 1;
    }
    std::array<double, 4> basis(int j, double t) const {
        std::array<double, 4> weights{1};
        for (int d = 1; d <= k; ++d) {
            double prev = 0;
            for (int r = 0; r < d; ++r) {
                double left = knots[j + 1 - d + r], right = knots[j + 1 + r];
                double w = weights[r] / (right - left);
                weights[r] = prev + (right - t) * w;
                prev = (t - left) * w;
            }
            weights[d] = prev;
        }
        return weights;
    }

  public:
    Spline(const Values &x, const Values &y, int degree)
        : k(degree), n(int(x.size())), knots(k + 1, x.front()), coef(y) {
        if (k == 2)
            for (int i = 1; i < n - 2; ++i)
                knots.push_back((x[i] + x[i + 1]) / 2);
        else
            for (int i = (k + 1) / 2; i < n - (k + 1) / 2; ++i)
                knots.push_back(x[i]);
        knots.insert(knots.end(), k + 1, x.back());
        // The collocation matrix has at most three bands each side of its diagonal.
        std::vector<std::array<double, 7>> m(n);
        auto at = [&](int i, int j) -> double & { return m[i][3 + j - i]; };
        for (int i = 0; i < n; ++i) {
            int j = span(x[i]);
            auto w = basis(j, x[i]);
            for (int r = 0; r <= k; ++r)
                at(i, j - k + r) = w[r];
        }
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j <= std::min(n - 1, i + k); ++j) {
                double scale = at(j, i) / at(i, i);
                for (int r = i + 1; r <= std::min(n - 1, i + k); ++r)
                    at(j, r) -= scale * at(i, r);
                coef[j] -= scale * coef[i];
            }
        }
        for (int i = n - 1; i >= 0; --i) {
            for (int j = i + 1; j <= std::min(n - 1, i + k); ++j)
                coef[i] -= at(i, j) * coef[j];
            coef[i] /= at(i, i);
        }
    }
    double operator()(double t) const {
        int j = span(t);
        auto w = basis(j, t);
        double v = 0;
        for (int r = 0; r <= k; ++r)
            v += coef[j - k + r] * w[r];
        return v;
    }
};
} // namespace pvlib::detail
