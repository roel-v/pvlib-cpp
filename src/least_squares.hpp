#pragma once
#include <pvlib/ivtools.hpp>
#include <Eigen/QR>
#include <span>
#include <stdexcept>

namespace pvlib::ivtools {
using Matrix = Eigen::MatrixXd;

inline Values least_squares(const Eigen::Ref<const Matrix> &a, std::span<const double> b) {
    if (a.rows() < a.cols() || a.rows() != static_cast<Eigen::Index>(b.size()))
        throw std::runtime_error("Insufficient independent samples");
    if (!a.allFinite())
        throw std::runtime_error("Nonfinite fit matrix");

    const Eigen::ColPivHouseholderQR<Matrix> qr(a);
    // Keep the absolute pivot floor in addition to Eigen's relative rank check.
    if (qr.rank() != a.cols() || qr.matrixR().diagonal().cwiseAbs().minCoeff() <= 1e-14)
        throw std::runtime_error("Rank deficient fit");
    const Eigen::Map<const Eigen::VectorXd> rhs(b.data(), a.rows());
    const Eigen::VectorXd result = qr.solve(rhs);
    return {result.data(), result.data() + result.size()};
}
} // namespace pvlib::ivtools
