#pragma once
#include <pvlib/systems.hpp>
#include <pvlib/location.hpp>
namespace pvlib::modelchain {
using location::Location;
using pvsystem::PVSystem;
struct Models {
    std::string dc, ac, aoi, temperature, spectral = "no_loss", dc_ohmic = "no_loss",
                                          losses = "no_loss", transposition = "haydavies",
                                          airmass = "kastenyoung1989", clearsky = "ineichen";
};
using pvsystem::Module;
using pvsystem::Values;
struct InputRow {
    double utc;
    std::vector<Module> weather;
};
using Input = std::vector<InputRow>;
struct ModelChainResult {
    double utc, ac = NAN, losses = 1;
    std::vector<Module> weather;
    spa::Position solar_position{};
    location::Airmass airmass{};
    Values albedo, aoi, aoi_modifier, spectral_modifier, effective_irradiance, cell_temperature,
        dc_ohmic_losses;
    std::vector<irradiance::Poa> total_irrad;
    std::vector<pvsystem::Diode> diode_params;
    std::vector<pvsystem::Points> dc;
    // Distinguish an unavailable quantity from missing data in an IV model.
    bool power_only = false;
};
class ModelChain {
    Models config;

  public:
    PVSystem system;
    Location location;
    ModelChain(PVSystem system, Location site, Models models = {});
    static ModelChain with_pvwatts(PVSystem system, Location site);
    static ModelChain with_sapm(PVSystem system, Location site);
    const Models &models() const { return config; }
    std::string infer_dc_model() const;
    std::string infer_temperature_model() const;
    std::string infer_aoi_model() const;
    std::string infer_ac_model() const;
    std::string infer_losses_model() const;
    std::string dc_model() const { return config.dc == "pvwatts" ? "pvwatts_dc" : config.dc; }
    void dc_model(std::string name);
    std::string ac_model() const { return config.ac + "_inverter"; }
    void ac_model(std::string name);
    std::string aoi_model() const {
        return config.aoi == "no_loss" ? "no_aoi_loss" : config.aoi + "_aoi_loss";
    }
    void aoi_model(std::string name);
    std::string spectral_model() const {
        return config.spectral == "no_loss" ? "no_spectral_loss"
                                            : config.spectral + "_spectral_loss";
    }
    void spectral_model(std::string name);
    std::string temperature_model() const { return config.temperature + "_temp"; }
    void temperature_model(std::string name);
    std::string dc_ohmic_model() const {
        return config.dc_ohmic == "no_loss" ? "no_dc_ohmic_loss" : config.dc_ohmic;
    }
    void dc_ohmic_model(std::string name);
    std::string losses_model() const {
        return config.losses == "no_loss" ? "no_extra_losses" : "pvwatts_losses";
    }
    void losses_model(std::string name);
    std::vector<ModelChainResult> results;
    ModelChain &complete_irradiance(const Input &);
    ModelChain &prepare_inputs(const Input &);
    ModelChain &prepare_inputs_from_poa(const Input &);
    ModelChain &run_model(const Input &);
    ModelChain &run_model_from_poa(const Input &);
    ModelChain &run_model_from_effective_irradiance(const Input &);
    ModelChain &effective_irradiance_model();
    ModelChain &dc_ohms_from_percent();
    ModelChain &no_dc_ohmic_loss() { return *this; }
    ModelChain &pvwatts_losses();
    ModelChain &no_extra_losses() {
        for (auto &r : results)
            r.losses = 1;
        return *this;
    }
    ModelChain &physical_aoi_loss() { return optical("physical"); }
    ModelChain &sapm_aoi_loss() { return optical("sapm"); }
    ModelChain &ashrae_aoi_loss() { return optical("ashrae"); }
    ModelChain &martin_ruiz_aoi_loss() { return optical("martin_ruiz"); }
    ModelChain &interp_aoi_loss() { return optical("interp"); }
    ModelChain &schlick_aoi_loss() { return optical("schlick"); }
    ModelChain &no_aoi_loss() { return optical("no_loss"); }
    ModelChain &sapm_spectral_loss() { return spectral("sapm"); }
    ModelChain &first_solar_spectral_loss() { return spectral("first_solar"); }
    ModelChain &no_spectral_loss() { return spectral("no_loss"); }
    ModelChain &sapm_temp() { return thermal("sapm"); }
    ModelChain &pvsyst_temp() { return thermal("pvsyst"); }
    ModelChain &faiman_temp() { return thermal("faiman"); }
    ModelChain &fuentes_temp() { return thermal("fuentes"); }
    ModelChain &noct_sam_temp() { return thermal("noct_sam"); }
    ModelChain &pvwatts_dc() { return electrical("pvwatts"); }
    ModelChain &sapm() { return electrical("sapm"); }
    ModelChain &desoto() { return electrical("desoto"); }
    ModelChain &cec() { return electrical("cec"); }
    ModelChain &pvsyst() { return electrical("pvsyst"); }
    ModelChain &sandia_inverter() { return conversion("sandia"); }
    ModelChain &pvwatts_inverter() { return conversion("pvwatts"); }
    ModelChain &adr_inverter() { return conversion("adr"); }

  private:
    enum class Mode { weather, poa, effective, complete };
    ModelChain &prepare(const Input &, Mode);
    ModelChain &run(const Input &, Mode);
    ModelChain &optical(const std::string &);
    ModelChain &spectral(const std::string &);
    ModelChain &thermal(const std::string &);
    ModelChain &electrical(const std::string &);
    ModelChain &conversion(const std::string &);
};
} // namespace pvlib::modelchain
