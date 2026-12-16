// pvlib 0.16.1 modelchain.py (LICENSE.pvlib)
#include "ascii.hpp"
#include <pvlib/modelchain.hpp>
#include "parameters.hpp"
#include <span>
namespace pvlib::modelchain {
using namespace pvsystem::params;
namespace {
bool common(const PVSystem &s, std::initializer_list<const char *> keys, bool thermal = false) {
    for (auto &a : s.arrays)
        if (!has(thermal ? a.temperature_model_parameters : a.module_parameters, keys))
            return false;
    return !s.arrays.empty();
}
enum class Stage { dc, ac, aoi, spectral, temperature, dc_ohmic, losses };
constexpr const char *pvwatts_keys[] = {"pdc0", "gamma_pdc"};
constexpr const char *sapm_keys[] = {
    "C2", "Mbvoc", "C3", "C1", "Aisc", "Cells_in_Series", "Aimp", "C0", "Voco",
    "Mbvmp", "Impo", "N", "Vmpo", "Bvoco", "Bvmpo", "Isco"};
constexpr const char *cec_keys[] = {
    "a_ref", "I_L_ref", "I_o_ref", "R_sh_ref", "R_s", "Adjust", "alpha_sc"};
constexpr const char *desoto_keys[] = {
    "a_ref", "I_L_ref", "I_o_ref", "R_sh_ref", "R_s", "alpha_sc"};
constexpr const char *pvsyst_keys[] = {
    "I_o_ref", "R_s", "R_sh_0", "I_L_ref", "mu_gamma", "alpha_sc",
    "cells_in_series", "gamma_ref", "R_sh_ref", "EgRef"};
struct Selection {
    Stage stage;
    const char *key;
    const char *display;
    std::span<const char *const> required_dc_keys{};
};
constexpr Selection choices[] = {
    {Stage::dc, "pvwatts", "pvwatts_dc", pvwatts_keys},
    {Stage::dc, "sapm", "sapm", sapm_keys},
    {Stage::dc, "cec", "cec", cec_keys},
    {Stage::dc, "desoto", "desoto", desoto_keys},
    {Stage::dc, "pvsyst", "pvsyst", pvsyst_keys},
    {Stage::ac, "pvwatts", "pvwatts_inverter"},
    {Stage::ac, "sandia", "sandia_inverter"},
    {Stage::ac, "adr", "adr_inverter"},
    {Stage::aoi, "no_loss", "no_aoi_loss"},
    {Stage::aoi, "sapm", "sapm_aoi_loss"},
    {Stage::aoi, "ashrae", "ashrae_aoi_loss"},
    {Stage::aoi, "physical", "physical_aoi_loss"},
    {Stage::aoi, "martin_ruiz", "martin_ruiz_aoi_loss"},
    {Stage::aoi, "interp", "interp_aoi_loss"},
    {Stage::aoi, "schlick", "schlick_aoi_loss"},
    {Stage::spectral, "no_loss", "no_spectral_loss"},
    {Stage::spectral, "sapm", "sapm_spectral_loss"},
    {Stage::spectral, "first_solar", "first_solar_spectral_loss"},
    {Stage::temperature, "sapm", "sapm_temp"},
    {Stage::temperature, "pvsyst", "pvsyst_temp"},
    {Stage::temperature, "faiman", "faiman_temp"},
    {Stage::temperature, "fuentes", "fuentes_temp"},
    {Stage::temperature, "noct_sam", "noct_sam_temp"},
    {Stage::dc_ohmic, "no_loss", "no_dc_ohmic_loss"},
    {Stage::dc_ohmic, "dc_ohms_from_percent", "dc_ohms_from_percent"},
    {Stage::losses, "no_loss", "no_extra_losses"},
    {Stage::losses, "pvwatts", "pvwatts_losses"},
};
const Selection &selection(Stage stage, const std::string &name) {
    for (const auto &choice : choices)
        if (stage == choice.stage && (name == choice.key || name == choice.display))
            return choice;
    throw std::invalid_argument("Invalid model " + name);
}
} // namespace
std::string ModelChain::dc_model() const {
    return selection(Stage::dc, config.dc).display;
}
std::string ModelChain::ac_model() const {
    return selection(Stage::ac, config.ac).display;
}
std::string ModelChain::aoi_model() const {
    return selection(Stage::aoi, config.aoi).display;
}
std::string ModelChain::spectral_model() const {
    return selection(Stage::spectral, config.spectral).display;
}
std::string ModelChain::temperature_model() const {
    return selection(Stage::temperature, config.temperature).display;
}
std::string ModelChain::dc_ohmic_model() const {
    return selection(Stage::dc_ohmic, config.dc_ohmic).display;
}
std::string ModelChain::losses_model() const {
    return selection(Stage::losses, config.losses).display;
}
ModelChain::ModelChain(PVSystem s, Location site, Models m)
    : config(m), system(std::move(s)), location(std::move(site)) {
    dc_model(m.dc);
    ac_model(m.ac);
    aoi_model(m.aoi);
    spectral_model(m.spectral);
    temperature_model(m.temperature);
    dc_ohmic_model(m.dc_ohmic);
    losses_model(m.losses);
}
ModelChain ModelChain::with_pvwatts(PVSystem s, Location site) {
    Models m;
    m.dc = m.ac = m.losses = "pvwatts";
    m.aoi = "physical";
    m.temperature = "sapm";
    m.transposition = "perez";
    return ModelChain(std::move(s), std::move(site), m);
}
ModelChain ModelChain::with_sapm(PVSystem s, Location site) {
    Models m;
    m.dc = m.aoi = m.temperature = m.spectral = "sapm";
    m.ac = "sandia";
    return ModelChain(std::move(s), std::move(site), m);
}
std::string ModelChain::infer_dc_model() const {
    if (common(system, {"A0", "A1", "C3"})) {
        return "sapm";
    }
    if (common(system, {"a_ref", "I_L_ref", "I_o_ref", "R_sh_ref", "R_s", "Adjust"})) {
        return "cec";
    }
    if (common(system, {"a_ref", "I_L_ref", "I_o_ref", "R_sh_ref", "R_s"})) {
        return "desoto";
    }
    if (common(system, {"gamma_ref", "mu_gamma", "I_L_ref", "I_o_ref", "R_sh_ref", "R_sh_0",
                        "R_sh_exp", "R_s"})) {
        return "pvsyst";
    }
    if (common(system, {"pdc0", "gamma_pdc"})) {
        return "pvwatts";
    }
    throw std::invalid_argument("Cannot infer dc model");
}
std::string ModelChain::infer_temperature_model() const {
    if (common(system, {"a", "b", "deltaT"}, true)) {
        return "sapm";
    }
    if (common(system, {"u_c", "u_v"}, true)) {
        return "pvsyst";
    }
    if (common(system, {"u0", "u1"}, true)) {
        return "faiman";
    }
    if (common(system, {"noct_installed"}, true)) {
        return "fuentes";
    }
    if (common(system, {"noct", "module_efficiency"}, true)) {
        return "noct_sam";
    }
    throw std::invalid_argument("Cannot infer temperature model");
}
std::string ModelChain::infer_aoi_model() const {
    if (common(system, {"L", "K", "n"})) {
        return "physical";
    }
    if (common(system, {"B0", "B1", "B2", "B3", "B4", "B5"})) {
        return "sapm";
    }
    if (common(system, {"b"})) {
        return "ashrae";
    }
    if (common(system, {"a_r"})) {
        return "martin_ruiz";
    }
    if (std::all_of(system.arrays.begin(), system.arrays.end(),
                    [](auto &a) { return !a.theta_ref.empty() && !a.iam_ref.empty(); }))
        return "interp";
    throw std::invalid_argument("Cannot infer aoi model");
}
std::string ModelChain::infer_ac_model() const {
    if (has(system.inverter_parameters, {"C0", "C1", "C2"})) {
        return "sandia";
    }
    if (has(system.inverter_parameters, {"ADRCoefficients"})) {
        if (system.num_arrays() > 1)
            throw std::invalid_argument("Multiple ADR inputs");
        return "adr";
    }
    if (has(system.inverter_parameters, {"pdc0"})) {
        return "pvwatts";
    }
    throw std::invalid_argument("Cannot infer ac model");
}
std::string ModelChain::infer_losses_model() const {
    throw std::invalid_argument("Cannot infer losses model");
}
void ModelChain::dc_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_dc_model();
    config.dc = validated_dc(name);
}
const char *ModelChain::validated_dc(const std::string &name) const {
    const auto &dc = selection(Stage::dc, name);
    if (system.arrays.empty())
        throw std::invalid_argument("No arrays");
    for (size_t i = 0; i < system.arrays.size(); ++i)
        for (auto key : dc.required_dc_keys)
            if (!system.arrays[i].module_parameters.count(key))
                throw std::invalid_argument(name + " DC array " + std::to_string(i) +
                                            " missing " + key);
    return dc.key;
}
void ModelChain::ac_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_ac_model();
    name = selection(Stage::ac, name).key;
    config.ac = name;
}
void ModelChain::aoi_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_aoi_model();
    name = selection(Stage::aoi, name).key;
    config.aoi = name;
}
void ModelChain::spectral_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = "no_loss";
    name = selection(Stage::spectral, name).key;
    config.spectral = name;
}
void ModelChain::temperature_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_temperature_model();
    name = selection(Stage::temperature, name).key;
    if (name != infer_temperature_model())
        throw std::invalid_argument("Inconsistent temperature model");
    config.temperature = name;
}
void ModelChain::dc_ohmic_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = "no_loss";
    name = selection(Stage::dc_ohmic, name).key;
    config.dc_ohmic = name;
}
void ModelChain::losses_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_losses_model();
    name = selection(Stage::losses, name).key;
    config.losses = name;
}
} // namespace pvlib::modelchain
