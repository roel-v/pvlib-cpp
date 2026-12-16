// pvlib 0.16.1 pvsystem.py and temperature.py (LICENSE.pvlib)
#include "ascii.hpp"
#include <pvlib/arrays.hpp>
#include <pvlib/atmosphere.hpp>
#include "parameters.hpp"
namespace pvlib::pvsystem {
using namespace params;
tracking::Orientation SingleAxisTrackerMount::get_orientation(double z, double a) const {
    auto p = tracking::singleaxis(z, a, axis_tilt, axis_azimuth, limits, backtrack, gcr,
                                  cross_axis_tilt);
    return {p.surface_tilt, p.surface_azimuth};
}
static const AbstractMount &checked_mount(const Array &a) {
    if (!a.mount)
        throw std::invalid_argument("Missing mount");
    return *a.mount;
}
Array::Array(std::shared_ptr<const AbstractMount> m, std::string type, std::string surface)
    : mount(std::move(m)), module_type(std::move(type)) {
    const auto &support = checked_mount(*this);
    if (!surface.empty()) {
        try {
            albedo = irradiance::get_ground_diffuse(180, 1, .25, surface);
        } catch (const std::out_of_range &) {
            albedo = .25;
        }
    }
    auto key = support.racking_model + "_" + module_type;
    static const std::map<std::string, std::array<double, 3>> presets{
        {"open_rack_glass_glass", {-3.47, -.0594, 3}},
        {"close_mount_glass_glass", {-2.98, -.0471, 1}},
        {"open_rack_glass_polymer", {-3.56, -.075, 3}},
        {"insulated_back_glass_polymer", {-2.81, -.0455, 0}}};
    if (presets.count(key)) {
        auto [a, b, d] = presets.at(key);
        temperature_model_parameters = {{"a", a}, {"b", b}, {"deltaT", d}};
    } else
        for (auto [name, u] :
             Module{{"freestanding", 29}, {"insulated", 15}, {"semi_integrated", 20}})
            if (key.find(name) != key.npos) {
                temperature_model_parameters = {{"u_c", u}, {"u_v", 0}};
                break;
            }
}
double Array::get_aoi(double z, double az) const {
    auto [t, a] = checked_mount(*this).get_orientation(z, az);
    return irradiance::aoi(t, a, z, az);
}
irradiance::Poa Array::get_irradiance(double z, double az, double dni, double ghi, double dhi,
                                      double extra, std::optional<double> am,
                                      std::optional<double> ground, std::string_view model,
                                      std::string_view perez) const {
    auto [t, a] = checked_mount(*this).get_orientation(z, az);
    if (!am)
        am = atmosphere::get_relative_airmass(z);
    return irradiance::get_total_irradiance(t, a, z, az, dni, ghi, dhi, extra, am,
                                            ground.value_or(albedo), {}, model, perez);
}
double Array::get_iam(double x, std::string model) const {
    ascii::to_lower(model);
    auto &m = module_parameters;
    if (model == "ashrae")
        return iam::ashrae(x, get(m, "b", .05));
    if (model == "martin_ruiz")
        return iam::martin_ruiz(x, get(m, "a_r", .16));
    if (model == "physical")
        return iam::physical(x, get(m, "n", 1.526), get(m, "K", 4), get(m, "L", .002),
                             find(m, "n_ar"));
    if (model == "schlick")
        return iam::schlick(x);
    if (model == "interp")
        return iam::interp(x, theta_ref, iam_ref, interp_method, normalize);
    if (model == "sapm")
        return iam::sapm(x,
                         {m.at("B0"), m.at("B1"), m.at("B2"), m.at("B3"), m.at("B4"), m.at("B5")});
    throw std::invalid_argument("IAM model");
}
iam::Regions Array::get_iam_diffuse(double t, std::string model, std::string marion) const {
    ascii::to_lower(model);
    auto &m = module_parameters;
    if (model == "marion_diffuse") {
        if (marion.empty() || marion == "interp")
            throw std::invalid_argument("Marion model");
        return iam::marion_diffuse([&](double x) { return get_iam(x, marion); }, t);
    }
    iam::Diffuse d;
    if (model == "martin_ruiz_diffuse")
        d = iam::martin_ruiz_diffuse(t, get(m, "a_r", .16), get(m, "c1", .4244), find(m, "c2"));
    else if (model == "schlick_diffuse")
        d = iam::schlick_diffuse(t);
    else
        throw std::invalid_argument("Diffuse model");
    return {d.sky, NAN, d.ground};
}
double Array::get_cell_temperature(double poa, double air, double wind, std::string_view model,
                                   std::optional<double> effective,
                                   std::optional<double> lw) const {
    auto &p = temperature_model_parameters;
    auto &m = module_parameters;
    if (model == "pvsyst")
        return temperature::pvsyst_cell(poa, air, wind, get(p, "u_c", 29), get(p, "u_v", 0),
                                        get(m, "module_efficiency", .1),
                                        get(m, "alpha_absorption", .9));
    if (model == "sapm")
        return temperature::sapm_cell(poa, air, wind, p.at("a"), p.at("b"), p.at("deltaT"),
                                      get(p, "irrad_ref", 1000));
    if (model == "faiman")
        return temperature::faiman(poa, air, wind, get(p, "u0", 25), get(p, "u1", 6.84));
    if (model == "faiman_rad")
        return temperature::faiman_rad(poa, air, wind, lw, get(p, "u0", 25), get(p, "u1", 6.84),
                                       get(p, "sky_view", 1), get(p, "emissivity", .88));
    if (model == "ross")
        return temperature::ross(poa, air, find(p, "noct"), find(p, "k"));
    if (model == "noct_sam")
        return temperature::noct_sam(poa, air, wind, p.at("noct"), p.at("module_efficiency"),
                                     effective, get(p, "transmittance_absorptance", .9),
                                     int(get(p, "array_height", 1)), get(p, "mount_standoff", 4));
    throw std::invalid_argument("Unknown or time-dependent temperature model");
}
std::vector<double> Array::get_cell_temperature(const std::vector<temperature::Weather> &samples,
                                                std::string_view model) const {
    auto &p = temperature_model_parameters;
    if (model == "fuentes")
        return temperature::fuentes(samples, p.at("noct_installed"),
                                    checked_mount(*this).module_height.value_or(5), get(p, "wind_height", 9.144),
                                    get(p, "emissivity", .84), get(p, "absorption", .83),
                                    get(p, "surface_tilt", 30), get(p, "module_width", .31579),
                                    get(p, "module_length", 1.2));
    std::vector<double> out;
    for (auto s : samples)
        out.push_back(get_cell_temperature(s.poa, s.air, s.wind, model));
    return out;
}
double Array::dc_ohms_from_percent() const {
    auto &m = module_parameters;
    for (auto pair :
         {std::pair{"V_mp_ref", "I_mp_ref"}, std::pair{"Vmpo", "Impo"}, std::pair{"Vmpp", "Impp"}})
        if (has(m, {pair.first, pair.second}))
            return pvsystem::dc_ohms_from_percent(m.at(pair.first), m.at(pair.second),
                                                  array_losses_parameters.at("dc_ohmic_percent"),
                                                  modules_per_string, strings);
    throw std::invalid_argument("Missing maximum-power reference pair");
}
} // namespace pvlib::pvsystem
