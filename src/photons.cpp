// pvlib-python 0.16.1 spectrum/{response,irradiance,mismatch}.py
#include <pvlib/spectrum.hpp>
#include "spline.hpp"
#include <sstream>
#include <cmath>
namespace pvlib::spectrum {
namespace {
constexpr double hc = 6.62607015e-34 * 299792458 / 1.602176634e-19 * 1e9;
void validate(const Spectrum &s) {
    if (s.nm.empty() || s.nm.size() != s.values.size())
        throw std::invalid_argument("Invalid wavelength grid");
}
Spectrum resample(const Spectrum &s, const Grid &nm) {
    validate(s);
    for (size_t i = 1; i < s.nm.size(); ++i)
        if (!(s.nm[i] > s.nm[i - 1]))
            throw std::invalid_argument("Expected increasing wavelengths");
    Spectrum out{nm, {}};
    for (double x : nm) {
        double y = 0;
        if (std::isnan(x))
            y = x;
        else if (x >= s.nm.front() && x <= s.nm.back()) {
            size_t i = std::lower_bound(s.nm.begin(), s.nm.end(), x) - s.nm.begin();
            y = s.values[i];
            if (x != s.nm[i])
                y = s.values[i - 1] +
                    (y - s.values[i - 1]) / (s.nm[i] - s.nm[i - 1]) * (x - s.nm[i - 1]);
        }
        out.values.push_back(y);
    }
    return out;
}
Spectrum convert(Spectrum s, bool qe, bool norm) {
    validate(s);
    double peak = 0;
    for (size_t i = 0; i < s.nm.size(); ++i) {
        auto &x = s.values[i];
        x = qe ? x / s.nm[i] * hc : x * s.nm[i] / hc;
        peak = std::max(peak, std::abs(x));
    }
    if (norm)
        for (double &x : s.values)
            x /= peak;
    return s;
}
double integrate(const Spectrum &s) {
    double sum = 0;
    for (size_t i = 1; i < s.values.size(); ++i)
        sum += (s.nm[i] - s.nm[i - 1]) * (s.values[i] + s.values[i - 1]) / 2;
    return sum;
}
} // namespace
Reference get_reference_spectra(std::istream &csv, const Grid &wavelengths,
                                const std::string &standard) {
    if (standard != "ASTM G173-03")
        throw std::invalid_argument("Unknown standard");
    Reference r;
    std::string line;
    std::getline(csv, line);
    std::getline(csv, line);
    while (std::getline(csv, line)) {
        if (line.empty())
            continue;
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        double x;
        if (!(row >> x))
            throw std::invalid_argument("Missing wavelength");
        for (auto s : {&r.extraterrestrial, &r.global, &r.direct}) {
            double y;
            if (!(row >> y))
                throw std::invalid_argument("Missing flux");
            s->nm.push_back(x);
            s->values.push_back(y);
        }
    }
    validate(r.global);
    if (!wavelengths.empty())
        for (auto s : {&r.extraterrestrial, &r.global, &r.direct})
            *s = resample(*s, wavelengths);
    return r;
}
Spectrum get_example_spectral_response(Grid nm) {
    static const detail::Spline curve(
        {290, 350, 400, 500, 650, 800, 900, 950, 1000, 1050, 1100, 1150, 1190},
        {0, .27, .37, .52, .71, .88, .97, 1, .93, .58, .21, .05, 0}, 3);
    if (nm.empty())
        for (int x = 280; x <= 1200; x += 5)
            nm.push_back(x);
    Grid y;
    for (double x : nm)
        y.push_back(x < 290 || x > 1190 ? 0 : curve(x));
    return {nm, y};
}
Spectrum sr_to_qe(Spectrum s, bool norm) { return convert(s, true, norm); }
Spectrum qe_to_sr(Spectrum s, bool norm) { return convert(s, false, norm); }
double average_photon_energy(const Spectrum &s) {
    validate(s);
    Spectrum photons = s;
    for (size_t i = 0; i < s.nm.size(); ++i) {
        if (s.values[i] < 0)
            throw std::invalid_argument("Negative flux");
        photons.values[i] *= s.nm[i] / hc;
    }
    return integrate(s) / integrate(photons);
}
double calc_spectral_mismatch_field(const Spectrum &sr, const Spectrum &sun, const Spectrum &ref) {
    auto fraction = [&](Spectrum s) {
        validate(s);
        auto response = resample(sr, s.nm);
        double total = integrate(s);
        for (size_t i = 0; i < s.nm.size(); ++i)
            s.values[i] *= response.values[i];
        return integrate(s) / total;
    };
    return fraction(sun) / fraction(ref);
}
} // namespace pvlib::spectrum
