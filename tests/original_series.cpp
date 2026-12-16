// Adapted from pvlib-python 0.16.1 tests. See LICENSE.pvlib.
#include <pvlib/ivtools.hpp>
#include <pvlib/temperature.hpp>
#include <pvlib/losses.hpp>
#include "../src/multifit.hpp"
#include <pvlib/scaling.hpp>
#include <iostream>
#include <iomanip>
#include <string>

int main() try {
    using namespace pvlib;
    std::cin.exceptions(std::ios::failbit | std::ios::badbit);
    std::cout << std::setprecision(17);
    std::string mode;
    size_t n;
    std::cin >> mode >> n;
    std::vector<double> x(n), y(n), result;
    if (mode == "wavelet") {
        double dt, speed;
        size_t count;
        std::cin >> dt >> speed >> count;
        scaling::Positions positions(count);
        for (auto &p : positions)
            std::cin >> p[0] >> p[1];
        for (double &value : x)
            std::cin >> value;
        auto out = scaling::wvm(x, positions, speed, dt);
        result = out.times;
        result.insert(result.end(), out.smoothed.begin(), out.smoothed.end());
        for (const auto &band : out.wavelet) {
            result.insert(result.end(), band.begin(), band.end());
            for (size_t j = 0; j < n; ++j)
                y[j] += band.at(j);
        }
        result.insert(result.end(), y.begin(), y.end());
    } else if (mode == "fuentes") {
        double noct;
        std::cin >> noct;
        std::vector<temperature::Weather> w(n);
        for (auto &s : w)
            std::cin >> s.seconds >> s.poa >> s.air >> s.wind;
        result = temperature::fuentes(w, noct);
    } else {
        for (size_t i = 0; i < n; ++i)
            std::cin >> x[i] >> y[i];
        if (mode == "derivative") {
            ivtools::Curve curve{x, y};
            for (size_t j = 2; j + 2 < n; ++j)
                result.push_back(ivtools::fit_detail::derivative(curve, j));
        } else if (mode == "kimber") {
            double wash, initial;
            std::cin >> wash >> initial;
            soiling::Series washes;
            if (wash >= 0)
                washes.push_back(wash);
            result = soiling::kimber(x, y, 6, .0015, 14, .3, washes, initial);
        } else if (mode == "hsu") {
            double threshold, tilt, fine, vf, window;
            std::cin >> threshold >> tilt >> fine >> vf >> window;
            soiling::Series slopes(n, tilt), pm(n, fine), coarse(n, 2 * fine);
            result = vf == 0 ? soiling::hsu(x, y, threshold, slopes, pm, coarse)
                             : soiling::hsu(x, y, threshold, slopes, pm, coarse, vf, .0001, window);
        } else if (mode == "sandia") {
            auto d = ivtools::fit_sandia_simple(x, y);
            result = {d.il, d.i0, d.rs, d.rsh, d.a};
        } else if (mode == "astm") {
            int points, order;
            ivtools::Pair bounds;
            std::cin >> points >> order >> bounds[0] >> bounds[1];
            auto a = ivtools::astm_e1036(x, y, bounds, bounds, points, points, order);
            result = {a.voc, a.isc, a.vmp, a.imp, a.pmp, a.ff};
        } else
            return 2;
    }
    for (double value : result)
        std::cout << value << '\n';
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
