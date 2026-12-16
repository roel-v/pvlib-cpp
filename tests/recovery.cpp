#include <pvlib/modelchain.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvsystem;
    using namespace pvlib::modelchain;
    Location site(32, -111, 700);
    Array a(FixedMount(30, 180));
    a.module_parameters = {{"pdc0", 320}, {"gamma_pdc", -.004}};
    a.temperature_model_parameters = {{"a", -3.47}, {"b", -.0594}, {"deltaT", 3}};
    PVSystem s({a}, {{"pdc0", 300}});
    auto preset = ModelChain::with_pvwatts(s, site);
    auto models = preset.models();
    models.clearsky = "simplified_solis";
    ModelChain chain(s, site, models);
#include "data/recovery/cases.inc"
    auto rejects = [](auto action) {
        try {
            action();
        } catch (const std::invalid_argument &) {
            return;
        }
        throw std::runtime_error("Expected invalid argument");
    };
    const Input samples{{1718989200, {{{"effective_irradiance", 800}, {"cell_temperature", 25}}}},
                        {1719003600, {{{"effective_irradiance", 0}, {"cell_temperature", 25}}}},
                        {1719018000, {{{"effective_irradiance", NAN}, {"cell_temperature", 25}}}}};
    // pvlib-python 0.16.1 ModelChain with PVWatts DC and AC, no extra losses.
    chain.losses_model("no_loss");
    chain.run_model_from_effective_irradiance(samples);
    if (!(std::abs(chain.results[0].ac - 246.10731738092767) < 1e-10) ||
        chain.results[1].ac != 0 || chain.results[2].ac != 0)
        return 2;
    auto malformed = samples;
    malformed[1].weather.clear();
    rejects([&] { chain.run_model_from_effective_irradiance(malformed); });
    if (chain.results.size() != 3 || !(chain.results.front().ac > 0))
        return 4;
    malformed[1].weather.emplace_back();
    try {
        chain.run_model_from_effective_irradiance(malformed);
        return 5;
    } catch (const std::out_of_range &error) {
        auto message = std::string(error.what());
        for (auto part : {"1719003600", "array 0", "effective_irradiance"})
            if (message.find(part) == std::string::npos)
                return 6;
    }
    const double original = chain.results.front().dc.front().p_mp;
    chain.pvwatts_losses();
    if (!std::isnan(chain.results.front().ac))
        return 7;
    const auto factor = chain.results.front().losses;
    chain.pvwatts_losses().no_extra_losses();
    if (chain.results.front().dc.front().p_mp != original * factor * factor)
        return 8;
    chain.pvwatts_dc().pvwatts_inverter();
    if (chain.results.front().dc.front().p_mp != original)
        return 9;
    auto &panel = chain.system.arrays.front();
    panel.module_parameters.erase("gamma_pdc");
    try {
        chain.run_model_from_effective_irradiance(samples);
        return 10;
    } catch (const std::invalid_argument &error) {
        if (std::string(error.what()).find("array 0 missing gamma_pdc") == std::string::npos)
            return 11;
    }
    panel.module_parameters["gamma_pdc"] = -.004;
    panel.array_losses_parameters["dc_ohmic_percent"] = 2;
    chain.dc_ohmic_model("dc_ohms_from_percent");
    rejects([&] { chain.run_model_from_effective_irradiance(samples); });
    panel.module_parameters["V_mp_ref"] = 32;
    panel.module_parameters["I_mp_ref"] = 10;
    rejects([&] { chain.run_model_from_effective_irradiance(samples); });
    chain.dc_ohmic_model("no_loss");
    chain.run_model_from_effective_irradiance(samples);
    rejects([&] { chain.dc_ohms_from_percent(); });
    rejects([&] { chain.sandia_inverter(); });
    rejects([&] { chain.adr_inverter(); });
    for (auto ac : {"sandia", "adr"}) {
        chain.ac_model(ac);
        rejects([&] { chain.run_model_from_effective_irradiance(samples); });
    }
    chain.system.arrays.push_back(a);
    rejects([&] { chain.run_model_from_effective_irradiance({}); });
    chain.system.inverter_parameters = {{"ADRCoefficients", 1}};
    rejects([&] { chain.infer_ac_model(); });

    struct Custom final : AbstractMount {
        pvlib::tracking::Orientation get_orientation(double, double) const override {
            return {30, 180};
        }
    };
    Array custom(std::make_shared<Custom>());
    auto copy = custom;
    auto moved = std::move(custom);
    rejects([&] { custom.get_aoi(30, 180); });
    moved.mount.reset();
    rejects([&] { moved.get_irradiance(30, 180, 700, 800, 100); });
    if (!(std::abs(copy.get_aoi(30, 180)) < 1e-5))
        return 3;
    Array b = a;
    b.temperature_model_parameters = {{"u0", 25}, {"u1", 6.84}};
    try {
        ModelChain mixed(PVSystem({a, b}, s.inverter_parameters), site, models);
        return 1;
    } catch (const std::invalid_argument &) {
    }
    return report(3, 9);
}
