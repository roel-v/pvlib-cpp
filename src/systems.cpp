// pvlib 0.16.1 pvsystem.PVSystem (LICENSE.pvlib)
#include "ascii.hpp"
#include <pvlib/systems.hpp>
#include <pvlib/pvarray.hpp>
#include <pvlib/spectrum.hpp>
#include "parameters.hpp"
namespace pvlib::pvsystem {
using namespace params;
PVSystem::PVSystem(std::vector<Array> a, Module inverter, Module losses)
    : arrays(std::move(a)), inverter_parameters(std::move(inverter)),
      losses_parameters(std::move(losses)) {
    if (arrays.empty())
        throw std::invalid_argument("No arrays");
}
namespace {
void require(size_t n, size_t count) {
    if (n != count)
        throw std::invalid_argument("Per-array input length");
}
} // namespace
double PVSystem::at(const Values &v, size_t i) const {
    if (v.size() == 1)
        return v.front();
    require(v.size(), arrays.size());
    return v.at(i);
}
std::optional<double> PVSystem::optional(const Values &v, size_t i) const {
    if (v.empty())
        return {};
    return at(v, i);
}
Points PVSystem::singlediode(const Diode &d, std::string_view method) const {
    return pvsystem::singlediode(d.il, d.i0, d.rs, d.rsh, d.a, method);
}
double PVSystem::i_from_v(double v, const Diode &d, std::string_view method) const {
    return pvsystem::i_from_v(v, d.il, d.i0, d.rs, d.rsh, d.a, method);
}
double PVSystem::pvwatts_losses() const {
    auto &m = losses_parameters;
    return pvsystem::pvwatts_losses(
        get(m, "soiling", 2), get(m, "shading", 3), get(m, "snow", 0), get(m, "mismatch", 2),
        get(m, "wiring", 2), get(m, "connections", 0.5), get(m, "lid", 1.5),
        get(m, "nameplate_rating", 1), get(m, "age", 0), get(m, "availability", 3));
}
double PVSystem::get_ac(std::string model, const Values &p, const Values &v) const {
    auto &m = inverter_parameters;
    ascii::to_lower(model);
    require(p.size(), arrays.size());
    if (model == "pvwatts")
        return inverter::pvwatts_multi(p, m.at("pdc0"), get(m, "eta_inv_nom", .96),
                                       get(m, "eta_inv_ref", .9637));
    require(v.size(), arrays.size());
    if (model == "sandia") {
        inverter::Sandia inv{m.at("Paco"), m.at("Pdco"), m.at("Vdco"), m.at("Pso"), m.at("C0"),
                             m.at("C1"),   m.at("C2"),   m.at("C3"),   m.at("Pnt")};
        return p.size() == 1 ? inverter::sandia(v[0], p[0], inv)
                             : inverter::sandia_multi(v, p, inv);
    }
    if (model == "adr" && p.size() == 1)
        return inverter::adr(v[0], p[0],
                             {m.at("Pacmax"), m.at("Pnom"), m.at("Vnom"), m.at("Vmin"),
                              m.at("Vmax"), m.at("Vdcmax"), m.at("MPPTHi"), m.at("MPPTLow"),
                              m.at("Pnt"), adr_coefficients});
    throw std::invalid_argument("AC model or unsupported MPPT count");
}
std::vector<double> PVSystem::get_aoi(double z, double az) const {

    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(a.get_aoi(z, az));
    }
    return out;
}
std::vector<double> PVSystem::get_iam(const Values &angle, std::string model) const {
    require(angle.size(), arrays.size());
    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(a.get_iam(angle[i], model));
    }
    return out;
}
std::vector<iam::Regions> PVSystem::get_iam_diffuse(const Values &tilt, std::string model,
                                                    std::string marion) const {
    require(tilt.size(), arrays.size());
    std::vector<iam::Regions> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(a.get_iam_diffuse(tilt[i], model, marion));
    }
    return out;
}
std::vector<double> PVSystem::dc_ohms_from_percent() const {

    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(a.dc_ohms_from_percent());
    }
    return out;
}
std::vector<irradiance::Poa> PVSystem::get_irradiance(double z, double az, const Values &dni,
                                                      const Values &ghi, const Values &dhi,
                                                      double extra, std::optional<double> am,
                                                      const Values &albedo,
                                                      std::string_view model) const {

    std::vector<irradiance::Poa> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(a.get_irradiance(z, az, at(dni, i), at(ghi, i), at(dhi, i), extra, am,
                                       albedo.empty() ? a.albedo : at(albedo, i), model));
    }
    return out;
}
std::vector<double> PVSystem::get_cell_temperature(const Values &poa, const Values &air,
                                                   const Values &wind, std::string_view model,
                                                   const Values &eff, const Values &ir) const {
    require(poa.size(), arrays.size());
    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(a.get_cell_temperature(poa[i], at(air, i), at(wind, i), model,
                                             optional(eff, i), optional(ir, i)));
    }
    return out;
}
ArraySeries PVSystem::get_cell_temperature_series(const Values &seconds, const ArraySeries &poa,
                                                   const WeatherSeries &air, const WeatherSeries &wind,
                                                   std::string_view model) const {
    const auto n = arrays.size();
    require(poa.size(), n);
    if (seconds.empty()) throw std::invalid_argument("Empty temperature series");
    auto aligned = [&](const Values &v) -> const Values & {
        if (v.size() != seconds.size()) throw std::invalid_argument("Weather time length");
        return v;
    };
    auto select = [&](const WeatherSeries &input, size_t i) -> const Values & {
        if (const auto *shared = std::get_if<Values>(&input)) return aligned(*shared);
        const auto &per_array = std::get<ArraySeries>(input);
        require(per_array.size(), n);
        return aligned(per_array.at(i));
    };
    ArraySeries result;
    result.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        const auto &irradiance = aligned(poa[i]);
        const auto &temp = select(air, i);
        const auto &speed = select(wind, i);
        std::vector<temperature::Weather> samples;
        samples.reserve(seconds.size());
        for (size_t j = 0; j < seconds.size(); ++j)
            samples.push_back({seconds[j], irradiance[j], temp[j], speed[j]});
        result.push_back(arrays[i].get_cell_temperature(samples, model));
    }
    return result;
}
std::vector<double> PVSystem::sapm_spectral_loss(double am) const {

    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(spectrum::spectral_factor_sapm(am, m));
    }
    return out;
}
std::vector<double> PVSystem::first_solar_spectral_loss(const Values &pw, double am) const {

    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(spectrum::spectral_factor_firstsolar(
            at(pw, i), am,
            a.spectral_coefficients.empty() ? std::optional<std::string>(a.cell_type)
                                            : std::nullopt,
            a.spectral_coefficients));
    }
    return out;
}
std::vector<double> PVSystem::sapm_effective_irradiance(const Values &direct, const Values &diffuse,
                                                        double am, const Values &aoi) const {
    require(direct.size(), arrays.size());
    require(diffuse.size(), arrays.size());
    require(aoi.size(), arrays.size());
    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(pvsystem::sapm_effective_irradiance(direct[i], diffuse[i], am, aoi[i], m));
    }
    return out;
}
std::vector<double> PVSystem::pvwatts_dc(const Values &e, const Values &t) const {
    require(e.size(), arrays.size());
    require(t.size(), arrays.size());
    std::vector<double> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(pvsystem::pvwatts_dc(e[i], t[i], m.at("pdc0"), m.at("gamma_pdc"),
                                           get(m, "temp_ref", 25), find(m, "k"),
                                           get(m, "cap_adjustment", 0) != 0));
    }
    return out;
}
std::vector<Points> PVSystem::sapm(const Values &e, const Values &t) const {
    require(e.size(), arrays.size());
    require(t.size(), arrays.size());
    std::vector<Points> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(pvsystem::sapm(e[i], t[i], m));
    }
    return out;
}
std::vector<Points> PVSystem::scale_voltage_current_power(const std::vector<Points> &data) const {
    require(data.size(), arrays.size());
    std::vector<Points> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];

        out.push_back(
            pvsystem::scale_voltage_current_power(data.at(i), a.modules_per_string, a.strings));
    }
    return out;
}
std::vector<Diode> PVSystem::calcparams_cec(const Values &e, const Values &t) const {
    require(e.size(), arrays.size());
    require(t.size(), arrays.size());
    std::vector<Diode> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(pvsystem::calcparams_cec(
            e[i], t[i], m.at("alpha_sc"), m.at("a_ref"), m.at("I_L_ref"), m.at("I_o_ref"),
            m.at("R_sh_ref"), m.at("R_s"), m.at("Adjust"), get(m, "EgRef", 1.121),
            get(m, "dEgdT", -.0002677), get(m, "irrad_ref", 1000), get(m, "temp_ref", 25)));
    }
    return out;
}
std::vector<Diode> PVSystem::calcparams_desoto(const Values &e, const Values &t) const {
    require(e.size(), arrays.size());
    require(t.size(), arrays.size());
    std::vector<Diode> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(pvsystem::calcparams_desoto(
            e[i], t[i], m.at("alpha_sc"), m.at("a_ref"), m.at("I_L_ref"), m.at("I_o_ref"),
            m.at("R_sh_ref"), m.at("R_s"), get(m, "EgRef", 1.121), get(m, "dEgdT", -.0002677),
            get(m, "irrad_ref", 1000), get(m, "temp_ref", 25)));
    }
    return out;
}
std::vector<Diode> PVSystem::calcparams_pvsyst(const Values &e, const Values &t) const {
    require(e.size(), arrays.size());
    require(t.size(), arrays.size());
    std::vector<Diode> out;
    for (size_t i = 0; i < arrays.size(); ++i) {
        auto &a = arrays[i];
        auto &m = a.module_parameters;
        out.push_back(pvsystem::calcparams_pvsyst(
            e[i], t[i], m.at("alpha_sc"), m.at("gamma_ref"), m.at("mu_gamma"), m.at("I_L_ref"),
            m.at("I_o_ref"), m.at("R_sh_ref"), m.at("R_sh_0"), m.at("R_s"), m.at("cells_in_series"),
            get(m, "R_sh_exp", 5.5), get(m, "EgRef", 1.121), get(m, "irrad_ref", 1000),
            get(m, "temp_ref", 25)));
    }
    return out;
}
} // namespace pvlib::pvsystem
