#include <pvlib/inverter.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::inverter;
    using pvlib::transformer::simple_efficiency;
#include "data/ac/cases.inc"
    try {
        sandia_multi({25, 30}, {100}, s);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    try {
        fit_sandia({}, 100, 1);
        return 3;
    } catch (const std::invalid_argument &) {
    }
    for (int kind = 0; kind < 3; ++kind) {
        std::vector<Measurement> data;
        double v = 200;
        for (auto level : {"Vmin", "Vnom", "Vmax"}) {
            for (double p : {1., 2., 3., 4.})
                data.push_back({.97 * p - 1e-6 * p * p, kind == 0 ? 1. : p,
                                kind == 1 ? 200. : v, level});
            v += 10;
        }
        try {
            auto fit = fit_sandia(data, 3, 0);
            if (kind != 2 || !(std::abs(fit.C0 + 1e-6) < 1e-12))
                return 4;
        } catch (const std::invalid_argument &) {
            if (kind == 2)
                return 5;
        }
    }
    return report(16, 223);
}
