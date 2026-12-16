// pvlib 0.16.1 modelchain.py (LICENSE.pvlib)
#include <pvlib/modelchain.hpp>
#include "parameters.hpp"
namespace pvlib::modelchain {
using namespace pvsystem::params;
namespace {
void require_dc(bool power_only, bool ohmic, const std::string &ac, size_t count) {
    if (ac == "adr" && count != 1)
        throw std::invalid_argument("ADR requires exactly one array");
    if (power_only && ohmic)
        throw std::invalid_argument("dc_ohms_from_percent requires i_mp unavailable from PVWatts DC");
    if (power_only && (ac == "sandia" || ac == "adr"))
        throw std::invalid_argument(ac + " requires v_mp unavailable from PVWatts DC");
}
} // namespace
ModelChain &ModelChain::prepare(const Input &data, Mode mode) {
    results.clear();
    const auto n = system.num_arrays();
    if (!n)
        throw std::invalid_argument("No arrays");
    for (auto &sample : data) {
        auto &inputs = sample.weather;
        if (inputs.size() != n && !(inputs.size() == 1 && mode == Mode::weather))
            throw std::invalid_argument("ModelChain UTC " + std::to_string(sample.utc) +
                                        " expected " + std::to_string(n) + " array inputs, got " +
                                        std::to_string(inputs.size()));
        ModelChainResult r{};
        r.utc = sample.utc;
        if (mode != Mode::effective) {
            r.solar_position =
                mode == Mode::complete
                    ? location.get_solarposition(r.utc)
                    : location.get_solarposition(r.utc, find(inputs.front(), "pressure"),
                                                 get(inputs.front(), "temp_air", 12));
            r.airmass = location.get_airmass(r.solar_position, config.airmass);
        }
        auto &p = r.solar_position;
        double extra =
            irradiance::get_extra_radiation(tools::day_of_year(tools::TimeZone{}.local(r.utc)));
        for (size_t i = 0; i < n; ++i) {
            auto &a = system.arrays[i];
            auto &w = r.weather.emplace_back(inputs[inputs.size() == 1 ? 0 : i]);
            if (mode == Mode::complete) {
                auto ghi = find(w, "ghi"), dni = find(w, "dni"), dhi = find(w, "dhi");
                if (bool(ghi) + bool(dni) + bool(dhi) == 2) {
                    std::optional<double> limit;
                    if (!dni)
                        limit = location.get_clearsky(r.utc, config.clearsky).dni;
                    auto c = irradiance::complete_irradiance(p.zenith, ghi, dhi, dni, limit);
                    w["ghi"] = c.ghi;
                    w["dhi"] = c.dhi;
                    w["dni"] = c.dni;
                }
                continue;
            }
            auto required = [&](const char *key) {
                auto it = w.find(key);
                if (it == w.end())
                    throw std::out_of_range("ModelChain input at UTC " + std::to_string(sample.utc) +
                                            " array " + std::to_string(i) + " missing " + key);
                return it->second;
            };
            w.emplace("wind_speed", 0);
            w.emplace("temp_air", 20);
            if (mode == Mode::effective) {
                double e = required("effective_irradiance");
                r.effective_irradiance.push_back(e);
                r.total_irrad.push_back({get(w, "poa_global", e), get(w, "poa_direct", NAN),
                                         get(w, "poa_diffuse", NAN), NAN, NAN});
                continue;
            }
            r.albedo.push_back(get(w, "albedo", a.albedo));
            r.aoi.push_back(a.get_aoi(p.apparent_zenith, p.azimuth));
            if (mode == Mode::weather)
                r.total_irrad.push_back(a.get_irradiance(
                    p.apparent_zenith, p.azimuth, required("dni"), required("ghi"), required("dhi"),
                    extra, r.airmass.airmass_relative, r.albedo.back(), config.transposition));
            else
                r.total_irrad.push_back({required("poa_global"), required("poa_direct"),
                                         required("poa_diffuse"), get(w, "poa_sky_diffuse", NAN),
                                         get(w, "poa_ground_diffuse", NAN)});
        }
        results.push_back(std::move(r));
    }
    return *this;
}
ModelChain &ModelChain::complete_irradiance(const Input &x) { return prepare(x, Mode::complete); }
ModelChain &ModelChain::prepare_inputs(const Input &x) { return prepare(x, Mode::weather); }
ModelChain &ModelChain::prepare_inputs_from_poa(const Input &x) { return prepare(x, Mode::poa); }
ModelChain &ModelChain::run_model(const Input &x) { return run(x, Mode::weather); }
ModelChain &ModelChain::run_model_from_poa(const Input &x) {
    return run(x, Mode::poa);
}
ModelChain &ModelChain::run_model_from_effective_irradiance(const Input &x) {
    return run(x, Mode::effective);
}
ModelChain &ModelChain::optical(const std::string &model) {
    for (auto &r : results)
        r.aoi_modifier =
            model == "no_loss" ? Values(system.num_arrays(), 1) : system.get_iam(r.aoi, model);
    return *this;
}
ModelChain &ModelChain::spectral(const std::string &model) {
    for (auto &r : results) {
        if (model == "sapm")
            r.spectral_modifier = system.sapm_spectral_loss(r.airmass.airmass_absolute);
        else if (model == "first_solar") {
            Values pw;
            for (auto &w : r.weather)
                pw.push_back(w.at("precipitable_water"));
            r.spectral_modifier = system.first_solar_spectral_loss(pw, r.airmass.airmass_absolute);
        } else
            r.spectral_modifier.assign(system.num_arrays(), 1);
    }
    return *this;
}
ModelChain &ModelChain::effective_irradiance_model() {
    for (auto &r : results) {
        r.effective_irradiance.clear();
        for (size_t i = 0; i < system.num_arrays(); ++i) {
            auto &p = r.total_irrad.at(i);
            double fd = get(system.arrays[i].module_parameters, "FD", 1);
            r.effective_irradiance.push_back(
                r.spectral_modifier.at(i) *
                (p.poa_direct * r.aoi_modifier.at(i) + fd * p.poa_diffuse));
        }
    }
    return *this;
}
ModelChain &ModelChain::thermal(const std::string &model) {
    for (auto &r : results)
        r.cell_temperature.resize(system.num_arrays());
    for (size_t i = 0; i < system.num_arrays(); ++i) {
        auto &a = system.arrays[i];
        std::vector<temperature::Weather> samples;
        bool need = false;
        for (auto &r : results) {
            auto &w = r.weather.at(i);
            double poa = r.total_irrad.at(i).poa_global, air = w.at("temp_air"),
                   wind = w.at("wind_speed");
            if (model == "fuentes")
                samples.push_back({r.utc, poa, air, wind});
            auto &cell = r.cell_temperature[i];
            if (w.count("cell_temperature"))
                cell = w.at("cell_temperature");
            else if (model == "sapm" && w.count("module_temperature"))
                cell = temperature::sapm_cell_from_module(
                    w.at("module_temperature"), poa, a.temperature_model_parameters.at("deltaT"));
            else if (model == "fuentes")
                need = true;
            else
                cell = a.get_cell_temperature(poa, air, wind, model, r.effective_irradiance.at(i));
        }
        if (need) {
            auto temp = a.get_cell_temperature(samples, "fuentes");
            for (size_t j = 0; j < results.size(); ++j)
                if (!results[j].weather.at(i).count("cell_temperature"))
                    results[j].cell_temperature[i] = temp.at(j);
        }
    }
    return *this;
}
ModelChain &ModelChain::electrical(const std::string &model) {
    for (auto &r : results) {
        auto &e = r.effective_irradiance;
        auto &t = r.cell_temperature;
        r.ac = NAN;
        r.losses = 1;
        r.power_only = model == "pvwatts";
        r.dc_ohmic_losses.clear();
        r.dc.clear();
        r.diode_params.clear();
        if (model == "pvwatts") {
            for (auto p : system.pvwatts_dc(e, t))
                r.dc.push_back({NAN, NAN, NAN, NAN, p});
        } else if (model == "sapm")
            r.dc = system.sapm(e, t);
        else {
            r.diode_params = model == "cec"      ? system.calcparams_cec(e, t)
                             : model == "desoto" ? system.calcparams_desoto(e, t)
                                                 : system.calcparams_pvsyst(e, t);
            for (auto &d : r.diode_params) {
                auto v = system.singlediode(d);
                for (auto x : {&v.i_sc, &v.i_mp, &v.v_oc, &v.v_mp, &v.p_mp, &v.i_x, &v.i_xx})
                    if (std::isnan(*x))
                        *x = 0;
                r.dc.push_back(v);
            }
        }
        r.dc = system.scale_voltage_current_power(r.dc);
    }
    return *this;
}
ModelChain &ModelChain::dc_ohms_from_percent() {
    for (const auto &row : results)
        require_dc(row.power_only, true, {}, system.num_arrays());
    auto resistance = system.dc_ohms_from_percent();
    for (auto &r : results) {
        r.ac = NAN;
        r.dc_ohmic_losses.clear();
        for (size_t i = 0; i < r.dc.size(); ++i) {
            auto &dc = r.dc.at(i);
            double loss = pvsystem::dc_ohmic_losses(resistance.at(i), dc.i_mp);
            r.dc_ohmic_losses.push_back(loss);
            dc.p_mp -= loss;
        }
    }
    return *this;
}
ModelChain &ModelChain::pvwatts_losses() {
    double factor = (100 - system.pvwatts_losses()) / 100;
    for (auto &r : results) {
        r.ac = NAN;
        r.losses = factor;
        for (auto &v : r.dc)
            for (auto x : {&v.i_sc, &v.i_mp, &v.v_oc, &v.v_mp, &v.p_mp, &v.i_x, &v.i_xx})
                *x *= factor;
    }
    return *this;
}
ModelChain &ModelChain::conversion(const std::string &model) {
    for (auto &r : results) {
        require_dc(r.power_only, false, model, system.num_arrays());
        Values p, v;
        for (auto &dc : r.dc) {
            p.push_back(dc.p_mp);
            v.push_back(dc.v_mp);
        }
        r.ac = system.get_ac(model, p, v);
        if (model == "pvwatts" && std::isnan(r.ac))
            r.ac = 0;
    }
    return *this;
}
ModelChain &ModelChain::run(const Input &input, Mode mode) {
    require_dc(config.dc == "pvwatts", config.dc_ohmic != "no_loss", config.ac, system.num_arrays());
    // Array parameters remain publicly editable after construction.
    validated_dc(config.dc);
    auto previous = std::move(results);
    try {
        prepare(input, mode);
        if (mode != Mode::effective)
            optical(config.aoi).spectral(config.spectral).effective_irradiance_model();
        thermal(config.temperature).electrical(config.dc);
        if (config.dc_ohmic != "no_loss")
            dc_ohms_from_percent();
        if (config.losses == "pvwatts")
            pvwatts_losses();
        else
            no_extra_losses();
        return conversion(config.ac);
    } catch (...) {
        results = std::move(previous);
        throw;
    }
}
} // namespace pvlib::modelchain
