// Adapted from pvlib-python 0.16.1 tests. See LICENSE.pvlib.
#include <pvlib/providers.hpp>
#include <pvlib/weather.hpp>
#include <pvlib/systems.hpp>
#include <pvlib/modelchain.hpp>
#include <pvlib/ivtools.hpp>
#include <pvlib/scaling.hpp>
#include <pvlib/bifacial.hpp>
#include <pvlib/clearsky.hpp>
#include <pvlib/irradiance.hpp>
#include <pvlib/inverter.hpp>
#include <pvlib/iam.hpp>
#include "../src/lambert.hpp"
#include <pvlib/astronomy.hpp>
#include <pvlib/spectrum.hpp>
#include <type_traits>
#include <pvlib/singlediode.hpp>
#include "../src/multifit.hpp"
#include <algorithm>
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <cmath>

namespace {
int checks = 0;
void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
    ++checks;
}
template <class E = std::invalid_argument, class F> void rejects(const char *label, F fn) {
    try {
        fn();
    } catch (const E &) {
        ++checks;
        return;
    }
    throw std::runtime_error(label);
}

void internal_fits() {
    using namespace pvlib::ivtools::fit_detail;
    auto near = [](double a, double b) {
        if (std::abs(a - b) > 1e-4)
            std::cerr << a << " vs " << b << '\n';
        return std::abs(a - b) <= 1e-4;
    };
    require(near(phi(2, 2, 2, 2, 2), 2) && near(phi(0, 2, 2, 2, 2), 3.4537) &&
                near(phi(2, 0, 2, 2, 2), .8526),
            "phi");
    require(std::isnan(phi(2, 2, 0, 2, 2)) && std::isnan(phi(2, 2, 2, 2, 0)) &&
                std::isnan(phi(0, 2, 2, 0, 2)) && std::isnan(phi(1, -1, -1, 1, 1)) &&
                near(phi(-1, 1, 1, -1, -1), 2.2079),
            "phi limits");
    require(near(update_shunt(0, 2, 2, 2, 2, 2), 502), "shunt fixed point");
    for (auto r : {update_shunt(2, 2, 2, 2, 2, 2), update_shunt(2, 2, 0, 2, 2, 2),
                   update_shunt(2, 2, 2, 0, 2, 2), update_shunt(2, 2, 2, 2, 0, 2),
                   update_shunt(2, 2, 2, 2, 2, 0), update_shunt(0, .2, -.1, .2, -1, 4),
                   update_shunt(-1, .2, 1, .3, 3, -.2), update_shunt(0, -1, 3, -.4, .5, .1)})
        require(std::isnan(r), "shunt nonfinite");
    auto io = [](double voc, double il, double value, double rs, double r, double a) {
        for (int j = 0; j < 9; ++j)
            if (std::abs(update_current(voc, il, value, rs, r, a)) <= 1e-8)
                break;
        return value;
    };
    require(near(io(2, 2, 2, 2, 2, 2), .5911) && near(io(2, 2, 2, 0, 2, 2), .5911) &&
                near(io(2, 2, 0, 2, 2, 2), 0) && near(io(2, 0, 2, 2, 2, 2), .00010161) &&
                near(io(0, 2, 2, 2, 2, 2), 17.9436),
            "current adjustment");
    require(std::isnan(io(2, 2, 2, 2, 2, 0)) && std::isnan(io(-1, -1, -1, -1, -1, -1)),
            "invalid current");
    rejects("mismatched curve", [] { shunt({{0, 1, 2}, {4, 3}}); });
    rejects("short curve", [] { shunt({{0, 1, 2, 3, 4}, {4, 3.9, 3.4, 2, 0}}); });
    require(near(shunt({{0, .2, .4, .6, .8, 1, 1.2, 1.4, 1.45, 1.5},
                        {3, 2.9, 2.8, 2.7, 2.6, 2.5, 2.4, 1.7, .8, 0}}),
                 -.232),
            "co-content shunt 1");
    require(near(shunt({{0, .1, .2, .3, .4, .5, .6, .7, .8, .9, 1, 1.1, 1.18, 1.2, 1.22},
                        {5, 4.9, 4.8, 4.7, 4.6, 4.5, 4.4, 4.3, 4.2, 4.1, 4, 3.8, 3.5, 1.7, 0}}),
                 -4.2076),
            "co-content shunt 2");
    for (auto method : {"newton", "brentq", "chandrupatla"})
        rejects<std::runtime_error>("solver iteration budget", [&] {
            pvlib::singlediode::bishop88_i_from_v(4, 7, 6e-7, .1, 20, .5, .01, 50, 0, -5.5, 3.28,
                                                  method, 0);
        });
}
void dispatch() {
    using namespace pvlib;
    using namespace pvlib::pvsystem;
    using namespace pvlib::modelchain;
    static_assert(std::is_abstract_v<AbstractMount>);
    std::vector<std::int64_t> ticks;
    std::vector<std::vector<Loss>> loss(3);
    for (int i = 0; i < 730; ++i) {
        auto t = 24 * i + 12;
        if (i < 365) {
            ticks.push_back(t);
            loss[0].push_back({t, .1});
        }
        loss[1].push_back({t, .05});
    }
    for (int day : {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334})
        loss[2].push_back({day * 24, .02});
    auto combined = combine_loss_factors(ticks, loss);
    require(combined.size() == 365 &&
                std::all_of(combined.begin(), combined.end(),
                            [](double x) { return std::abs(x - .1621) < 1e-12; }),
            "loss alignment");
    Array a;
    require(a.cell_type.empty() && a.temperature_model_parameters.empty(), "empty module");
    for (auto model : {"sapm", "noct_sam", "fuentes"})
        rejects<std::out_of_range>("missing thermal parameter", [&] {
            a.get_cell_temperature({{0, 1000, 25, 1}, {3600, 1000, 25, 1}}, model);
        });
    auto rack = std::make_shared<FixedMount>();
    rack->racking_model = "open_rack";
    Array glass(rack, "glass_glass");
    require(glass.temperature_model_parameters ==
                Module{{"a", -3.47}, {"b", -.0594}, {"deltaT", 3}},
            "rack parameters");
    FixedMount mount;
    mount.racking_model = "semi_integrated";
    mount.module_height = 3;
    Array panel(mount);
    require(panel.temperature_model_parameters.at("u_c") == 20, "PVsyst preset");
    panel.temperature_model_parameters = {{"noct_installed", 45}};
    PVSystem one({panel});
    Values air(3, 25), wind(3, 1);
    auto series = one.get_cell_temperature_series({0, 3600, 7200}, {{1000, 1000, 1000}}, air, wind,
                                                  "fuentes");
    require(series.at(0) ==
                temperature::fuentes({{0, 1000, 25, 1}, {3600, 1000, 25, 1}, {7200, 1000, 25, 1}},
                                     45, 3),
            "mount height");
    rejects("weather alignment", [&] {
        one.get_cell_temperature_series({0, 3600}, {{1000, 1000}}, air, wind, "fuentes");
    });
    Module inv = {{"Paco", 250},        {"Pdco", 259.5220505}, {"Vdco", 40.24260317},
                  {"Pso", 1.771614224}, {"C0", -2.48e-5},      {"C1", -9.01e-5},
                  {"C2", 6.69e-4},      {"C3", -.0189},        {"Pnt", .02}};
    a.strings = 3;
    a.modules_per_string = 2;
    PVSystem two({a, panel}, inv);
    require(two.num_arrays() == 2 && PVSystem{}.num_arrays() == 1, "system creation");
    require(std::abs(PVSystem({a}, inv).get_ac("sandia", {100}, {42}) - 95.66423902842283) < 1e-10,
            "Sandia AC");
    require(std::abs(two.get_ac("sandia", {100, 50}, {42, 35}) - 144.1710725938096) < 1e-10,
            "multi AC");
    rejects("effective irradiance size",
            [&] { two.sapm_effective_irradiance({1}, {1, 1}, 2, {1, 1}); });
    auto scaled = two.scale_voltage_current_power({{5, 4, 3, 2, 8, 2, 1}, {5, 4, 3, 2, 8, 2, 1}});
    auto s = scaled.at(0);
    require(s.i_sc == 15 && s.i_mp == 12 && s.v_oc == 6 && s.v_mp == 4 && s.p_mp == 48 &&
                s.i_x == 6 && s.i_xx == 3 && scaled.at(1).p_mp == 8,
            "IV scaling");
    for (auto name : {"America/Phoenix", "Asia/Kathmandu", "Asia/Yangon", "Etc/GMT+5",
                      "US/Mountain", "UTC", "Etc/GMT-7", "US/Arizona"}) {
        location::Location tucson(32.2, -111, 700, tools::TimeZone(name), "Tucson");
        require(tucson.tz().name() == name && tucson.name == "Tucson" && tucson.altitude == 700,
                "location zone identity");
    }
    location::Location site(32, -111, 700);
    rejects("bad zone", [] { location::Location bad(32, -111, 700, 20); });
    rejects("event method", [&] { site.get_sun_rise_set_transit(0, "unknown"); });
    a.module_parameters = {{"gamma_pdc", -.004}, {"pdc0", 100}, {"b", .05}};
    a.temperature_model_parameters = glass.temperature_model_parameters;
    PVSystem pair({a, a}, {{"pdc0", 200}});
    ModelChain good(pair, site);
    pair.arrays[1].temperature_model_parameters = {{"u_c", 29}, {"u_v", 0}};
    rejects("temperature conflict", [&] { ModelChain bad(pair, site); });
    pair.arrays[1] = a;
    pair.arrays[1].module_parameters.erase("pdc0");
    rejects("missing DC parameter", [&] {
        Models config;
        config.dc = "pvwatts";
        ModelChain bad(pair, site, config);
    });
}
void radiation() {
    using namespace pvlib::irradiance;
    auto inverse = [](double xtol) {
        return ghi_from_poa_driesse_2024(30, 180, 80, 90, 20, 1366.1, {}, .25, xtol);
    };
    rejects("negative tolerance", [&] { inverse(-3.14159); });
    require(inverse(3.141592).iterations < inverse(.01).iterations, "bisection tolerance");
    auto gti = gti_dirint({{20140624, 175, 20, 100, 80, 90, 101325, 70},
                           {20140624, 175, 300, 70, 45, 135, 101325, 80},
                           {20140624, 175, 1000, 10, 20, 180, 101325, 20}},
                          30, 180);
    const double values[][3] = {{21.05796198, 0, 21.05796198},
                                {295.0607019, 38.20346345, 268.0467738},
                                {931.79627208, 689.81549269, 283.5817439}};
    for (size_t i = 0; i < 3; ++i)
        require(std::abs(gti.at(i).ghi - values[i][0]) < 1e-6 &&
                    std::abs(gti[i].dni - values[i][1]) < 1e-6 &&
                    std::abs(gti[i].dhi - values[i][2]) < 1e-6,
                "GTI dew point");
    for (auto x : {std::array<double, 2>{1, .999971}, {5, .723088}, {12, .548811}, {20, .471068}})
        require(std::abs(.5 / pvlib::irradiance::clearness_index_zenith_independent(.5, x[0]) -
                         x[1]) < 1e-5,
                "prime factor");
#include "../src/dirint_tables.inc"
    require(coeffs[0] == .38523 && coeffs[46] == .22997 &&
                coeffs[((3 * 6 + 2) * 7 + 6) * 5 + 3] == 1.03226,
            "DIRINT coefficients");
    using namespace pvlib::spectrum;
    std::istringstream csv;
    rejects("spectral standard", [&] { get_reference_spectra(csv, {}, "bad"); });
    require(std::isnan(average_photon_energy({{300, 315, 400}, {1, NAN, 2}})) &&
                std::isnan(average_photon_energy({{300, 315, 400}, {NAN, NAN, NAN}})),
            "missing spectrum");
    using namespace pvlib::solarposition;
    rejects("event direction", [] { sun_rise_set_transit_ephem({}, 0, {}, "unknown"); });
    for (auto x : {std::array<double, 3>{14 * 3600 + 21 * 60 + 55.2132, -3.935172, -70.682338},
                   {23 * 3600 + 47 * 60 + 42.9828, -4.117227, 70.72118825},
                   {19 * 3600 + 4 * 60 + 44.634, -4.026295, .00080125}})
        require(std::abs(hour_angle(x[0], -105.1786, x[1]) - x[2]) < 1.e-10, "Golden hour angle");
}
void files() {
    using namespace pvlib::iotools;
    std::istringstream midc(
        ",Year,DOY,CST,Global\n1,2019,319,0000,1.5,extra\n2,2019,319,2359,2,extra\n");
    auto m = read_midc(midc, {{"Global", "ghi"}}, true);
    require(m.columns.at(0) == "Unnamed: 0" && m.numeric(0, "ghi") == 1.5 &&
                m.utc.at(1) - m.utc.at(0) == 86340,
            "MIDC short header");
    std::istringstream psm(
        "Source,Location ID,City,State,Country,Latitude,Longitude,Time Zone,Elevation,Local Time "
        "Zone,Version\nNSRDB,1,-,-,-,40,-105,-7,1600,-7,4.0.1\nYear,Month,Day,Hour,Minute,GHI,"
        "\"GaAs (Bauhuis et al., 2009)\",\"InGaP (Gray, "
        "2008)\"\n2023,1,1,0,0,0,0.1,0.2\n2023,1,1,1,0,5,0.3,0.4\n");
    auto p = read_nsrdb_psm4(psm, false);
    require(p.columns.size() == 8 && p.numeric(1, "GaAs (Bauhuis et al., 2009)") == .3 &&
                p.numeric(0, "InGaP (Gray, 2008)") == .2,
            "quoted PSM4 fields");
    std::istringstream srml("94255\t2018\t1001\t0\t7324\t0\t2001\t0\t2017\t0\n1\t1\t2\t12\t3\t11\t5"
                            "\t12\t4\t99\n1\t2\t3\t12\t4\t12\t2\t12\t1\t12\n");
    auto s = read_srml(srml);
    require(s.numeric(0, "ghi_1") == 2 && s.numeric(0, "7324") == 3 && s.numeric(0, "2001") == 5 &&
                std::isnan(s.numeric(0, "dni_7")) && s.numeric(0, "dni_7_flag") == 99,
            "SRML mapping and flag");
    std::istringstream empty;
    rejects("BSRN invalid record", [&] { read_bsrn(empty, {"9999"}); });
    rejects("PVGIS format", [&] { read_pvgis_hourly(empty, "txt"); });
    rejects("PVGIS format", [&] { read_pvgis_tmy(empty, "txt"); });
    rejects("PVGIS empty", [&] { read_pvgis_hourly(empty, "csv"); });
    rejects("PVGIS incomplete", [&] { read_pvgis_tmy(empty, "csv"); });
    Transport bad = [](const Request &) { return Response{400, "Bad request"}; };
    rejects<ProviderError>("PVGIS HTTP", [&] { get_pvgis_hourly(bad, 45, 8); });
    rejects<ProviderError>("CAMS HTTP", [&] {
        get_cams(bad, 55, 12, "2020-01-01", "2020-01-02", "test@example.invalid");
    });
    rejects("CAMS identifier", [&] {
        get_cams(bad, 55, 12, "2020-01-01", "2020-01-02", "test@example.invalid", "invalid");
    });
    Request last;
    Transport capture = [&](const Request &r) {
        last = r;
        return Response{400, "bad"};
    };
    rejects<ProviderError>("PVGIS additional inputs", [&] {
        get_pvgis_hourly(capture, 45, 8, 90,
                         {{"angle", "30"},
                          {"pvtechchoice", "CIS"},
                          {"trackingtype", "2"},
                          {"pvcalculation", "1"},
                          {"peakpower", "10"},
                          {"loss", "5"}});
    });
    require(last.params.at("aspect") == "-90" && last.params.at("angle") == "30" &&
                last.params.at("loss") == "5" && last.params.at("pvtechchoice") == "CIS",
            "PVGIS routing");
}
void limits() {
    using namespace pvlib;
    const double x[] = {0, 1e-10, 1, 10, 100, 1e10, 1e100, 1e300};
    const double expected[] = {0,
                               9.999999999e-11,
                               .5671432904097838,
                               1.7455280027406994,
                               3.38563014029005,
                               20.028685413304952,
                               224.8431064451185,
                               684.2472086297608};
    for (int j = 0; j < 8; ++j)
        require(std::abs(pvlib::detail::positive_w(x[j]) - expected[j]) <= 1.e-14 * expected[j],
                "Lambert W");
    auto d = ivtools::fit_desoto(31, 8.71, 38.3, 9.43, .005658, -.13788, 60, 1.121, -.0002677, 25,
                                 1000, pvsystem::Diode{9.4, 3e-10, .3, 125, 1.6});
    require(std::abs(d.R_sh_ref - 125.79877346) < .0001 &&
                std::abs(d.I_o_ref - 3.22463495e-10) < 1e-15,
            "De Soto initial");
    rejects("IAM source", [] { iam::convert("unknown", {.05}, "physical"); });
    rejects("IAM fit", [] { iam::fit({0, 50}, {1, .9}, "unknown"); });
    rejects<std::runtime_error>(
        "IAM nonfinite", [] { iam::fit({0, 50}, {1, .9}, "ashrae", [](double) { return NAN; }); });
    rejects("MPPT length", [] { inverter::sandia_multi({1, 2}, {1}, {}); });
    rejects("WVM sampling", [] { scaling::wvm({1, 2}, {{0, 0}, {1, 1}}, 5, 0); });
    rejects("GTI rear", [] {
        irradiance::gti_dirint(
            {{1, 175, 20, 100, 80, 90}, {1, 175, 300, 170, 45, 135}, {1, 175, 1000, 110, 20, 180}},
            30, 180);
    });
    std::vector<double> y(200, 500), clear = y;
    y[90] = 570;
    for (double step : {.5, 31.})
        rejects("interval", [&] { clearsky::detect_clearsky(y, clear, step, true); });
    rejects("window", [&] { clearsky::detect_clearsky(y, clear, 5); });
    auto a = clearsky::detect_clearsky(y, clear, 4.5, true);
    auto b = clearsky::detect_clearsky(y, clear, 4.5, false,
                                       {58.75, 75, 64.375, -45, 80, .009375, 58.75});
    require(a.samples == b.samples && a.max_diff_flag == b.max_diff_flag && a.windows == b.windows,
            "interpolated thresholds");
}
void geometry() {
    using namespace pvlib::bifacial;
    auto vf = vf_ground_sky_2d_integ(0, .518, 1.5, 3.5, 1000, 0, .05);
    require(vf >= 0 && vf < 1, "ground sky integration");
    for (auto model : {"haydavies", "perez", "perez-driesse", "not_a_model"})
        rejects("sky model", [&] {
            ants2d::get_irradiance(0, 180, 60, 180, .5, 2.5, 4, 700, 200, 1000, .2, model);
        });
    using Bounds = std::vector<std::array<double, 2>>;
    auto rows = [](ants2d::Segments s) {
        return ants2d::get_irradiance(45, 180, 60, 225, .5, 2.5, 4, 700, 200, 1000, .2, "isotropic",
                                      {}, {}, s)
            .rows;
    };
    ants2d::IrradianceInput named{45, 180, 60, 225, .5, 2.5, 4, 700, 200, 1000, .2, "isotropic"};
    auto direct = rows(1).front().poa_front;
    require(ants2d::irradiance_from(named).rows.front().poa_front == direct, "named scalar");
    named.albedo = std::vector<double>(10, .2);
    require(ants2d::irradiance_from(named).rows.front().poa_front == direct, "named segments");
    auto values = [](Row r) {
        return std::array<double, 12>{r.poa_front,
                                      r.poa_front_direct,
                                      r.poa_front_diffuse,
                                      r.poa_front_sky_diffuse,
                                      r.poa_front_ground_diffuse,
                                      r.shaded_fraction_front,
                                      r.poa_back,
                                      r.poa_back_direct,
                                      r.poa_back_diffuse,
                                      r.poa_back_sky_diffuse,
                                      r.poa_back_ground_diffuse,
                                      r.shaded_fraction_back};
    };
    auto half = rows(Bounds{{0, .5}, {.5, 1}});
    for (int i = 0; i < 2; ++i)
        require(values(half.at(i)) == values(rows(2).at(i)), "half rows");
    require(values(rows(Bounds{{.25, .5}}).at(0)) == values(rows(4).at(1)), "quarter row");
    auto reflect = [](std::vector<double> albedo) {
        return ants2d::get_irradiance(0, 180, 0, 180, .1, .05, 20, 1000, 0, 1000, albedo,
                                      "isotropic", {}, {}, 10000, 20, 0, 0, 2);
    };
    rejects("albedo count", [&] { reflect({.5, .1}); });
    std::vector<double> albedo(10, .5);
    albedo.resize(20, .1);
    auto r = reflect(albedo);
    require(r.rows.size() == 10000 && std::abs(r.rows.front().poa_back_ground_diffuse - 50) <= .1 &&
                std::abs(r.rows.back().poa_back_ground_diffuse - 250) <= .5,
            "nonuniform albedo");
}
} // namespace
int main() try {
    files();
    dispatch();
    internal_fits();
    radiation();
    limits();
    geometry();
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
