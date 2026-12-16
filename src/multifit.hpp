// Private numerical kernels shared by multifit and its parity checks.
#pragma once
#include <pvlib/ivtools.hpp>

namespace pvlib::ivtools::fit_detail {

double shunt(const Curve& curve);
double derivative(const Curve& curve, size_t index);
double phi(double im, double il, double io, double r, double a);
double update_shunt(double vm, double im, double il, double io, double r, double a);
double update_current(double voc, double il, double& io, double rs, double r, double a);

} // namespace pvlib::ivtools::fit_detail
