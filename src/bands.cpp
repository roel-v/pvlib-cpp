// Bird model as implemented by pvlib 0.16.1 spectrum/spectrl2.py (LICENSE.pvlib).
#include <pvlib/spectrum.hpp>
#include <pvlib/atmosphere.hpp>
#include <pvlib/irradiance.hpp>
#include <pvlib/tools.hpp>
#include <algorithm>
namespace pvlib::spectrum {
namespace {
struct Coeff {
    double nm, et, vapor, ozone, mixed;
};
constexpr Coeff table[] = {
#include "band_table.inc"
};
static_assert(sizeof(table) / sizeof(Coeff) == 122);
struct Transmission {
    double rayleigh, aerosol, water, mixed, scatter, absorb;
};
} // namespace
Bands spectrl2(double zenith, double aoi, double tilt, const Albedo &albedo, double pressure,
               double am, double pw, double ozone, double aod, int day, double scattering,
               double alpha, double variation, double asymmetry) {
    if (albedo.values.size() != 1 && albedo.values.size() != 122)
        throw std::invalid_argument("Expected one or 122 albedos");
    Bands out;
    const double d = irradiance::get_extra_radiation(day, 1, "spencer");
    const double z = tools::cosd(zenith), proj = std::max(tools::cosd(aoi), 0.);
    const double h = 22. / 6370, ozone_mass = (1 + h) / sqrt(z * z + 2 * h);
    const double l = log(1 - asymmetry), b = l * (.0783 + l * (-.3824 - l * .5874)),
                 a = l * (1.459 + l * (.1595 + l * .4129));
    auto forward = [&](double x) { return 1 - .5 * exp((a + b * x) * x); };
    for (auto c : table) {
        double nm = c.nm, um = nm / 1000;
        double optical = atmosphere::angstrom_aod_at_lambda(aod, 500, alpha, nm);
        double omega = scattering * exp(-variation * pow(log(nm / 400), 2));
        auto transmission = [&](double mass) {
            double absolute = mass * pressure / 101300;
            double vapor = c.vapor * pw * mass, mixed = c.mixed * absolute;
            return Transmission{exp(-absolute / (pow(um, 4) * (115.6406 - 1.3366 / (um * um)))),
                                exp(-optical * mass),
                                exp(-.2385 * vapor / pow(1 + 20.07 * vapor, .45)),
                                exp(-1.41 * mixed / pow(1 + 118.3 * mixed, .45)),
                                exp(-omega * optical * mass),
                                exp(-(1 - omega) * optical * mass)};
        };
        auto t = transmission(am), p = transmission(1.8);
        double to = exp(-c.ozone * ozone * ozone_mass);
        double et = c.et * d, dni = et * t.rayleigh * t.aerosol * t.water * to * t.mixed;
        double rs = p.mixed * p.water * p.absorb *
                    (.5 * (1 - p.rayleigh) + (1 - forward(1 / 1.8)) * p.rayleigh * (1 - p.scatter));
        double rg = albedo.values[albedo.values.size() == 1 ? 0 : out.wavelength.size()];
        double common = et * z * to * t.mixed * t.water * t.absorb;
        double ir = common * (1 - pow(t.rayleigh, .95)) * .5;
        double ia = common * pow(t.rayleigh, 1.5) * (1 - t.scatter) * forward(z);
        double ig = (dni * z + ir + ia) * rs * rg / (1 - rs * rg);
        double dhi = (ir + ia + ig) * (nm <= 450 ? pow((nm + 550) / 1000, 1.8) : 1);
        double sky =
            irradiance::haydavies(tilt, 0, dhi, dni, et, {}, {}, proj / std::max(z, .01745));
        double ground = irradiance::get_ground_diffuse(tilt, dni * z + dhi, rg);
        out.wavelength.push_back(nm);
        out.dni_extra.push_back(et);
        out.dni.push_back(dni);
        out.dhi.push_back(dhi);
        out.poa_sky_diffuse.push_back(sky);
        out.poa_ground_diffuse.push_back(ground);
        out.poa_direct.push_back(dni * proj);
        out.poa_global.push_back(dni * proj + sky + ground);
    }
    return out;
}
} // namespace pvlib::spectrum
