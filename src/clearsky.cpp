// From pvlib-python 0.16.1 clearsky.py. See LICENSE.pvlib.
#include <pvlib/clearsky.hpp>
#include <pvlib/tools.hpp>
#include <pvlib/atmosphere.hpp>
#include <algorithm>
namespace pvlib::clearsky {
using std::exp;
using std::pow;
Components ineichen(double z, double m, double tl, double h, double extra, bool enhance) {
    double c = std::max(tools::cosd(z), 0.), f1 = exp(-h / 8000), f2 = exp(-h / 1250);
    double trans = exp(-(.0000392 * h + .0387) * m * (f1 + f2 * (tl - 1)));
    if (enhance)
        trans *= exp(.01 * pow(m, 1.8));
    double ghi = (.0000509 * h + .868) * extra * c * tl / tl * std::fmax(trans, 0.);
    double direct = extra * std::fmax((.664 + .163 / f1) * exp(-.09 * m * (tl - 1)), 0.);
    double limit = (1 - (.1 - .2 * exp(-tl)) / (.1 + .882 / f1)) / c;
    double dni = std::min(ghi * std::fmin(std::fmax(limit, 0.), 1e20), direct);
    return {ghi, dni, ghi - dni * c};
}
double haurwitz(double z) {
    double c = tools::cosd(z);
    return c > 0 ? 1098 * c * exp(-.059 / c) : 0;
}
Components simplified_solis(double e, double a, double w, double pressure, double extra) {
    w = std::max(w, .2);
    double p = std::log(pressure / 101325), l = std::log(w), s = std::max(tools::sind(e), 1e-30);
    double i = extra * (.12 * pow(w, .56) * a * a + .97 * pow(w, .032) * a + 1.08 * pow(w, .0051) +
                        .071 * p);
    double tb = (1.82 + .056 * l + .0071 * l * l) * a + (.33 + .045 * l + .0096 * l * l) +
                (.0089 * w + .13) * p;
    double b = (.00925 * a * a + .0148 * a - .0172) * l + (-.7565 * a * a + .5057 * a + .4557);
    double tg = (1.24 + .047 * l + .0061 * l * l) * a + (.27 + .043 * l + .009 * l * l) +
                (.0079 * w + .1) * p;
    double g = -.0147 * l - .3079 * a * a + .2846 * a + .3798;
    double td = a < .05 ? (86 * w - 13800) * pow(a, 4) + (-3.11 * w + 79.4) * pow(a, 3) +
                              (-.23 * w + 74.8) * a * a + (.092 * w - 8.86) * a +
                              (.0042 * w + 3.12) - .83 * pow(1 + a, -17.2) * p
                        : (-.21 * w + 11.6) * pow(a, 4) + (.27 * w - 20.7) * pow(a, 3) +
                              (-.134 * w + 15.5) * a * a + (.0554 * w - 5.71) * a +
                              (.0057 * w + 2.94) - .71 * pow(1 + a, -15) * p;
    double d = -.337 * a * a + .63 * a + .116 + p / (18 + 152 * a);
    return {i * exp(-tg / pow(s, g)) * s, i * exp(-tb / pow(s, b)), i * exp(-td / pow(s, d))};
}
Bird bird(double z, double m, double a380, double a500, double water, double ozone, double pressure,
          double extra, double asym, double albedo) {
    double p = atmosphere::get_absolute_airmass(m, pressure), o = ozone * m, w = m * water;
    double ray = exp(-.0903 * pow(p, .84) * (1 + p - pow(p, 1.01)));
    double oz =
        1 - .1611 * o * pow(1 + 139.48 * o, -.3034) - .002715 * o / (1 + .044 * o + .0003 * o * o);
    double gas = exp(-.0127 * pow(p, .26)),
           vap = 1 - 2.4959 * w / (pow(1 + 79.034 * w, .6828) + 6.385 * w);
    double a = atmosphere::bird_hulstrom80_aod_bb(a380, a500);
    double aerosol = exp(-pow(a, .873) * (1 + a - pow(a, .7088)) * pow(m, .9108));
    double taa = 1 - .1 * (1 - m + pow(m, 1.06)) * (1 - aerosol);
    double rs = .0685 + (1 - asym) * (1 - aerosol / taa);
    double dni = .9662 * extra * aerosol * vap * gas * oz * ray, c = z < 90 ? tools::cosd(z) : 0;
    double direct = dni * c;
    double sky = extra * c * .79 * oz * gas * vap * taa *
                 (.5 * (1 - ray) + asym * (1 - aerosol / taa)) / (1 - m + pow(m, 1.02));
    double ghi = (direct + sky) / (1 - albedo * rs);
    return {direct, ghi, dni, ghi - direct};
}
} // namespace pvlib::clearsky
