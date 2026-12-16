// Scalar decomposition from pvlib-python 0.16.1 irradiance.py. See LICENSE.pvlib.
#include <pvlib/irradiance.hpp>
#include <pvlib/atmosphere.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
#include <limits>
#include <map>
#include <cmath>
#include <stdexcept>

namespace pvlib::irradiance {
using tools::cosd;

static double disc_kn(double k, double am) {
    const bool cloudy = k <= .6;
    const double a = cloudy ? .512 + k * (-1.56 + k * (2.286 - 2.222 * k))
                            : -5.743 + k * (21.77 + k * (-27.49 + 11.56 * k));
    const double b = cloudy ? .37 + .962 * k : 41.4 + k * (-118.5 + k * (66.05 + 31.9 * k));
    const double c =
        cloudy ? -.28 + k * (.932 - 2.048 * k) : -47.01 + k * (184.2 + k * (-222 + 73.81 * k));
    const double clear = .866 + am * (-.122 + am * (.0121 + am * (-.000653 + .000014 * am)));
    return clear - (a + b * std::exp(c * am));
}
Disc disc(double ghi, double z, int day, std::optional<double> pressure, double floor,
          double cutoff, double max_am) {
    const double extra = get_extra_radiation(day, 1370);
    const double k = clearness_index(ghi, z, extra, floor, 1);
    double am = atmosphere::get_relative_airmass(z, "kasten1966");
    if (pressure)
        am = atmosphere::get_absolute_airmass(am, *pressure);
    am = std::min(am, max_am);
    const double beam = disc_kn(k, am) * extra;
    return {z > cutoff || ghi < 0 || beam < 0 ? 0 : beam, k, am};
}

namespace {
Erbs from_fraction(double ghi, double z, double cutoff, double k, double f) {
    const double diffuse = ghi * f;
    const double beam = (ghi - diffuse) / cosd(z);
    if (z > cutoff || ghi < 0 || beam < 0)
        return {0, ghi, k};
    return {beam, diffuse, k};
}
} // namespace

Erbs erbs_driesse(double ghi, double z, std::optional<int> day, std::optional<double> extra,
                  double floor, double cutoff) {
    if (!day && !extra)
        throw std::invalid_argument("Provide day or dni_extra");
    ghi = std::max(ghi, 0.);
    const double k = clearness_index(ghi, z, extra ? *extra : get_extra_radiation(*day), floor, 1);
    double f = 1 - .09 * k;
    if (k > .792)
        f = .165;
    else if (k > .216)
        f = (((12.26911439571261 * k - 16.470508424697307) * k + 4.246926715218317) * k -
             .11390583806313881) *
                k +
            .946296633571001;
    return from_fraction(ghi, z, cutoff, k, f);
}

Erbs orgill_hollands(double ghi, double z, int day, std::optional<double> extra, double floor,
                     double cutoff) {
    const double k = clearness_index(ghi, z, extra ? *extra : get_extra_radiation(day), floor, 1);
    const double f = k > .75 ? .177 : k >= .35 ? 1.557 - 1.84 * k : 1 - .249 * k;
    return from_fraction(ghi, z, cutoff, k, f);
}

Erbs boland(double ghi, double z, int day, double a, double b, double floor, double cutoff) {
    const double k = clearness_index(ghi, z, get_extra_radiation(day), floor, 1);
    return from_fraction(ghi, z, cutoff, k, 1 / (1 + std::exp(a * (k - b))));
}

Erbs louche(double ghi, double z, int day, double cutoff) {
    const double extra = get_extra_radiation(day);
    const double k = clearness_index(ghi, z, extra);
    const double kb = -10.627 * std::pow(k, 5) + 15.307 * std::pow(k, 4) - 5.205 * std::pow(k, 3) +
                      .994 * k * k - .059 * k + .002;
    const double beam = kb * extra;
    if (z > cutoff || ghi < 0 || beam < 0)
        return {0, ghi, k};
    return {beam, ghi - beam * cosd(z), k};
}

Components campbell_norman(double z, double tau, double pressure, double extra) {
    const double am =
        atmosphere::get_absolute_airmass(atmosphere::get_relative_airmass(z, "simple"), pressure);
    const double fraction = std::pow(tau, am);
    const double beam = extra * fraction;
    const double diffuse = .3 * (1 - fraction) * extra * cosd(z);
    return {diffuse + beam * cosd(z), beam, diffuse};
}

double dni(double ghi, double dhi, double z, std::optional<double> clear, double tolerance,
           double zero, double limit) {
    const double value = (ghi - dhi) / cosd(z);
    if (value < 0 || (z >= zero && value != 0))
        return std::numeric_limits<double>::quiet_NaN();
    if (clear && z >= limit && z < zero && value > *clear * tolerance)
        return *clear * tolerance;
    return value;
}

Components complete_irradiance(double z, std::optional<double> ghi, std::optional<double> dhi,
                               std::optional<double> beam, std::optional<double> clear) {
    if (ghi && dhi && !beam)
        beam = dni(*ghi, *dhi, z, clear);
    else if (beam && dhi && !ghi)
        ghi = *dhi + *beam * cosd(z);
    else if (beam && ghi && !dhi)
        dhi = *ghi - *beam * cosd(z);
    else
        throw std::invalid_argument("Provide exactly two irradiance components");
    return {*ghi, *beam, *dhi};
}
} // namespace pvlib::irradiance

namespace pvlib::irradiance {
using tools::cosd;
namespace {
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();
#include "dirint_tables.inc"

double correction(double k, double z, std::optional<double> dew, const std::vector<double> &primes,
                  size_t i, bool delta) {
    double diff = -1;
    if (delta) {
        double sum = 0;
        int count = 0;
        for (auto j : {i - 1, i + 1})
            if (j < primes.size()) {
                double d = std::abs(k - primes[j]);
                if (!std::isnan(d)) {
                    sum += d;
                    ++count;
                }
            }
        if (!count)
            return nan_value;
        diff = sum / count;
    }
    double w = dew ? std::exp(.07 * *dew - .075) : -1;
    if (!(k >= 0 && k <= 1 && z >= 0 && (w >= 0 || w == -1) && diff <= 1))
        return nan_value;
    auto bin = [](double x, std::initializer_list<double> edges) {
        return std::upper_bound(edges.begin(), edges.end(), x) - edges.begin();
    };
    auto a = bin(k, {.24, .4, .56, .7, .8}), b = bin(z, {25, 40, 55, 70, 80});
    auto c = delta ? bin(diff, {.015, .035, .07, .15, .3}) : 6;
    auto d = dew ? bin(w, {1, 2, 3}) : 4;
    return coeffs[((a * 6 + b) * 7 + c) * 5 + d];
}
} // namespace
Inverse ghi_from_poa_driesse_2024(double tilt, double facing, double z, double az, double poa,
                                  double extra, std::optional<double> am, double albedo,
                                  double xtol) {
    if (xtol <= 0)
        throw std::invalid_argument("xtol must be positive");
    if (std::isnan(poa))
        return {nan_value, false, 0};
    if (poa <= 0)
        return {0, true, 0};
    auto residual = [&](double ghi) {
        auto e = erbs_driesse(ghi, z, {}, extra);
        return get_total_irradiance(tilt, facing, z, az, e.dni, ghi, e.dhi, extra, am, albedo, {},
                                    "perez-driesse")
                   .poa_global -
               poa;
    };
    double a = 0, step = std::max(1.25 * (extra * cosd(z)), 10.);
    const double fa = residual(a), fb = residual(step);
    if (fa == 0)
        return {0, true, 0};
    if (fb == 0)
        return {step, true, 0};
    if (std::isnan(fa) || std::isnan(fb) || std::signbit(fa) == std::signbit(fb))
        return {nan_value, false, -1};
    for (int n = 1; n <= 25; ++n) {
        step *= .5;
        const double x = a + step, fx = residual(x);
        if (std::isnan(fx))
            return {nan_value, false, -1};
        if (std::signbit(fx) == std::signbit(fa))
            a = x;
        if (fx == 0 || step < xtol + 4 * std::numeric_limits<double>::epsilon() * std::abs(x))
            return {x, true, n};
    }
    return {a, false, 25};
}
std::vector<double> dirint(const std::vector<Horizontal> &s, bool delta, double floor,
                           double cutoff) {
    std::vector<double> result, primes;
    for (auto &x : s) {
        auto d = disc(x.ghi, x.zenith, x.day, x.pressure, floor, cutoff);
        result.push_back(d.dni);
        primes.push_back(clearness_index_zenith_independent(d.kt, d.airmass, 1));
    }
    for (size_t i = 0; i < s.size(); ++i)
        result[i] *= correction(primes[i], s[i].zenith, s[i].dew, primes, i, delta);
    return result;
}
std::vector<double> dirindex(const std::vector<Horizontal> &s, bool delta, double floor,
                             double cutoff) {
    auto clear = s;
    for (auto &x : clear)
        x.ghi = x.ghi_clear;
    auto result = dirint(s, delta, floor, cutoff), base = dirint(clear, delta, floor, cutoff);
    for (size_t i = 0; i < s.size(); ++i)
        result[i] = std::max(s[i].dni_clear * result[i] / base[i], 0.);
    return result;
}
std::vector<TiltedResult> gti_dirint(const std::vector<Tilted> &s, double tilt, double facing,
                                     bool delta, bool rear, int iterations, std::string_view model,
                                     std::string_view pm) {
    if (iterations <= 0 ||
        std::none_of(s.begin(), s.end(), [](auto &x) { return x.incidence < 90; }))
        throw std::invalid_argument("Need front incidence and positive iterations");
    const auto n = s.size();
    std::vector<TiltedResult> out(n);
    struct State {
        double extra, am, guess, k = 0, best = 9999;
    };
    std::vector<State> state;
    std::vector<double> prime(n), best_prime(n);
    for (auto &x : s)
        state.push_back({get_extra_radiation(x.day, 1370),
                         atmosphere::get_absolute_airmass(
                             atmosphere::get_relative_airmass(x.zenith, "kasten1966"), x.pressure),
                         x.poa});
    auto beam = [&](size_t i, double k, const std::vector<double> &p, bool vary) {
        auto &u = state[i];
        return std::max(disc_kn(k, std::min(u.am, 12.)) * u.extra, 0.) *
               correction(p[i], s[i].zenith, s[i].dew, p, i, vary);
    };
    for (int it = 0; it < iterations; ++it) {
        const double weight = it < 3 ? 1 : it < 10 ? .5 : it < 20 ? .25 : .125;
        for (size_t i = 0; i < n; ++i) {
            auto &u = state[i];
            u.k = clearness_index(u.guess, s[i].incidence, u.extra);
            prime[i] = clearness_index_zenith_independent(u.k, u.am);
        }
        bool all = true;
        for (size_t i = 0; i < n; ++i) {
            auto &u = state[i];
            auto &x = s[i];
            const double dni = beam(i, u.k, prime, delta), cz = cosd(x.zenith);
            const double ghi = u.k * (u.extra * std::max(cz, .065)),
                         dhi = std::max(ghi - dni * cz, 0.);
            double err = get_total_irradiance(tilt, facing, x.zenith, x.azimuth, dni, ghi, dhi,
                                              u.extra, u.am, x.albedo, {}, model, pm)
                             .poa_global -
                         x.poa;
            if (!it || std::abs(err) < u.best) {
                u.best = std::min(u.best, std::abs(err));
                out[i] = {ghi, dni, dhi, u.best <= 1};
                best_prime[i] = prime[i];
            }
            if (x.incidence < 90 && !out[i].converged)
                all = false;
            u.guess = std::max(u.guess - weight * err, 1.);
        }
        if (all)
            break;
    }
    // Rear incidence uses the same local date and half-day for the mean,
    // and the original best prime for the DIRINT coefficient.
    struct Mean {
        double sum = 0;
        int count = 0;
    };
    std::map<std::pair<int, bool>, Mean> groups;
    for (size_t i = 0; i < n; ++i) {
        auto &x = s[i];
        if (x.incidence > 65 && x.incidence < 80 && (x.azimuth < 180 || x.azimuth > 180) &&
            !std::isnan(best_prime[i])) {
            auto &g = groups[{x.date, x.azimuth < 180}];
            g.sum += best_prime[i];
            ++g.count;
        }
    }
    for (size_t i = 0; i < n; ++i) {
        auto &x = s[i];
        if (x.incidence < 90)
            continue;
        out[i] = {nan_value, nan_value, nan_value, false};
        auto &g = groups[{x.date, x.azimuth < 180}];
        if (!rear || !g.count ||
            !(x.incidence >= 90 && x.zenith < 90 && (x.azimuth < 180 || x.azimuth > 180)))
            continue;
        double k = g.sum / g.count * (1.031 * std::exp(-1.4 / (.9 + 9.4 / state[i].am)) + .1);
        double dni = beam(i, k, best_prime, false), proj = dni * cosd(x.zenith), ct = cosd(tilt);
        double dhi = (2 * x.poa - proj * x.albedo * (1 - ct)) / (1 + ct + x.albedo * (1 - ct));
        out[i] = {proj + dhi, dni, dhi, std::isfinite(proj + dhi)};
    }
    return out;
}
} // namespace pvlib::irradiance
