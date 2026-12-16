#include "lambert.hpp"
#include <boost/math/special_functions/lambert_w.hpp>
#include <cmath>
#include <limits>

namespace pvlib::detail {
double positive_w(double x) {
    // Invalid model inputs propagate as missing values. Callers with a known log
    // argument handle overflow before reaching this function.
    if (!std::isfinite(x))
        return std::numeric_limits<double>::quiet_NaN();
    using namespace boost::math::policies;
    const double w = boost::math::lambert_w0(x, policy<domain_error<ignore_error>>{});
    // A final Newton step stabilizes the voltage chosen by the power optimizer.
    // Scale by exp(-w) to avoid overflow for large positive arguments.
    return w - (w - x * std::exp(-w)) / (1 + w);
}
} // namespace pvlib::detail
