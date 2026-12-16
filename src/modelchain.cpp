// pvlib 0.16.1 modelchain.py (LICENSE.pvlib)
#include "ascii.hpp"
#include <pvlib/modelchain.hpp>
#include "parameters.hpp"
namespace pvlib::modelchain {
using namespace pvsystem::params;
namespace {
bool common(const PVSystem &s, std::initializer_list<const char *> keys, bool thermal = false) {
    for (auto &a : s.arrays)
        if (!has(thermal ? a.temperature_model_parameters : a.module_parameters, keys))
            return false;
    return !s.arrays.empty();
}
void validate(const std::string &model, std::initializer_list<std::string> valid) {
    if (std::find(valid.begin(), valid.end(), model) == valid.end())
        throw std::invalid_argument("Invalid model " + model);
}
} // namespace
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
    validate(name, {"pvwatts", "sapm", "cec", "desoto", "pvsyst"});
    if (name == "sapm" &&
        !common(system, {"C2", "Mbvoc", "C3", "C1", "Aisc", "Cells_in_Series", "Aimp", "C0", "Voco",
                         "Mbvmp", "Impo", "N", "Vmpo", "Bvoco", "Bvmpo", "Isco"}))
        throw std::invalid_argument("Missing sapm parameters");
    if (name == "desoto" &&
        !common(system, {"a_ref", "I_L_ref", "I_o_ref", "R_sh_ref", "R_s", "alpha_sc"}))
        throw std::invalid_argument("Missing desoto parameters");
    if (name == "cec" &&
        !common(system, {"a_ref", "I_L_ref", "I_o_ref", "R_sh_ref", "R_s", "Adjust", "alpha_sc"}))
        throw std::invalid_argument("Missing cec parameters");
    if (name == "pvsyst" &&
        !common(system, {"I_o_ref", "R_s", "R_sh_0", "I_L_ref", "mu_gamma", "alpha_sc",
                         "cells_in_series", "gamma_ref", "R_sh_ref", "EgRef"}))
        throw std::invalid_argument("Missing pvsyst parameters");
    if (name == "pvwatts" && !common(system, {"pdc0", "gamma_pdc"}))
        throw std::invalid_argument("Missing pvwatts parameters");
    config.dc = name;
}
void ModelChain::ac_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_ac_model();
    validate(name, {"pvwatts", "sandia", "adr"});
    config.ac = name;
}
void ModelChain::aoi_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_aoi_model();
    validate(name, {"no_loss", "sapm", "ashrae", "physical", "martin_ruiz", "interp", "schlick"});
    config.aoi = name;
}
void ModelChain::spectral_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = "no_loss";
    validate(name, {"no_loss", "sapm", "first_solar"});
    config.spectral = name;
}
void ModelChain::temperature_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_temperature_model();
    validate(name, {"sapm", "pvsyst", "faiman", "fuentes", "noct_sam"});
    if (name != infer_temperature_model())
        throw std::invalid_argument("Inconsistent temperature model");
    config.temperature = name;
}
void ModelChain::dc_ohmic_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = "no_loss";
    validate(name, {"no_loss", "dc_ohms_from_percent"});
    config.dc_ohmic = name;
}
void ModelChain::losses_model(std::string name) {
    ascii::to_lower(name);
    if (name.empty())
        name = infer_losses_model();
    validate(name, {"no_loss", "pvwatts"});
    config.losses = name;
}
} // namespace pvlib::modelchain
