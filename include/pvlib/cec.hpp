#pragma once
#include <string>
namespace pvlib::ivtools {
// Optional pvlib::cec target requires a double precision SSC library.
struct Cec {
    double il, i0, rs, rsh, a, adjust;
};
Cec fit_cec_sam(const std::string &celltype, double vm, double im, double voc, double isc,
                double alpha, double beta, double gamma, double cells, double reference = 25);
} // namespace pvlib::ivtools
