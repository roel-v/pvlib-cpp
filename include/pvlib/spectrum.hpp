#pragma once
#include <initializer_list>
#include <istream>
#include <optional>
#include <string>
#include <vector>
#include <stdexcept>
namespace pvlib::spectrum {
// Supply exactly one of module type and coefficients. Water in cm,
// absolute airmass except JRC, angles in degrees, pressure in Pa.
double spectral_factor_firstsolar(double pw, double am,
                                  std::optional<std::string> module_type = std::nullopt,
                                  const std::vector<double> &coefficients = {}, double min_pw = .1,
                                  double max_pw = 8, double min_am = .58, double max_am = 10);
double spectral_factor_pvspec(double am, double kc,
                              std::optional<std::string> module_type = std::nullopt,
                              const std::vector<double> &coefficients = {});
double spectral_factor_jrc(double am, double kc,
                           std::optional<std::string> module_type = std::nullopt,
                           const std::vector<double> &coefficients = {});
double spectral_factor_caballero(double pw, double am, double aod500,
                                 std::optional<std::string> module_type = std::nullopt,
                                 const std::vector<double> &coefficients = {});
double spectral_factor_polo(double pw, double am, double aod500, double aoi, double pressure,
                            std::optional<std::string> module_type = std::nullopt,
                            const std::vector<double> &coefficients = {}, double albedo = .2);

using Grid = std::vector<double>;
struct Spectrum {
    Grid nm, values;
};
struct Reference {
    Spectrum extraterrestrial, global, direct;
};
// Read an ASTM G173-03 CSV with two header rows. Empty grid keeps native spacing.
Reference get_reference_spectra(std::istream &csv, const Grid &wavelengths = {},
                                const std::string &standard = "ASTM G173-03");
Spectrum get_example_spectral_response(Grid wavelengths = {});
Spectrum sr_to_qe(Spectrum sr, bool normalize = false);
Spectrum qe_to_sr(Spectrum qe, bool normalize = false);
double average_photon_energy(const Spectrum &flux); // eV
double calc_spectral_mismatch_field(const Spectrum &sr, const Spectrum &sun,
                                    const Spectrum &reference);

struct Bands {
    Grid wavelength, dni_extra, dhi, dni, poa_sky_diffuse, poa_ground_diffuse, poa_direct,
        poa_global;
};
// Single scene, degrees, Pa, cm water, atm-cm ozone. One albedo or 122 spectral values.
// Irradiance components in W/m^2/nm.
struct Albedo {
    Grid values;
    Albedo(double value) : values{value} {}
    Albedo(std::initializer_list<double> list) : values(list) {}
    Albedo(const Grid &grid) : values(grid) {}
};
Bands spectrl2(double apparent_zenith, double aoi, double surface_tilt, const Albedo &ground_albedo,
               double surface_pressure, double relative_airmass, double precipitable_water,
               double ozone, double aerosol_turbidity_500nm, int dayofyear,
               double scattering_albedo_400nm = .945, double alpha = 1.14,
               double wavelength_variation_factor = .095, double aerosol_asymmetry_factor = .65);
} // namespace pvlib::spectrum
