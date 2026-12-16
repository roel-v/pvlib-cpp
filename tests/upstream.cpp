// Replay numerical calls from pvlib-python 0.16.1 tests. See LICENSE.pvlib.
#include <pvlib/tools.hpp>
#include <pvlib/atmosphere.hpp>
#include <pvlib/solarposition.hpp>
#include <pvlib/irradiance.hpp>
#include <pvlib/clearsky.hpp>
#include <pvlib/tracking.hpp>
#include <pvlib/pvlib.hpp>
#include <pvlib/pvsystem.hpp>
#include <pvlib/pvarray.hpp>
#include <pvlib/iam.hpp>
#include <pvlib/inverter.hpp>
#include <pvlib/temperature.hpp>
#include <pvlib/singlediode.hpp>
#include <pvlib/spectrum.hpp>
#include <pvlib/bifacial.hpp>
#include <pvlib/dates.hpp>
#include <pvlib/location.hpp>
#include <pvlib/losses.hpp>
#include <pvlib/systems.hpp>
#include <pvlib/modelchain.hpp>
#include <pvlib/scaling.hpp>
#include <iostream>
#include <limits>
#include <cmath>

namespace {
constexpr double missing = std::numeric_limits<double>::quiet_NaN();
constexpr double infinity = std::numeric_limits<double>::infinity();
const char *current = "";
int comparisons = 0, failures = 0;
bool negative = false;
pvlib::spa::Events local_events(double utc, double lat, double lon, double delta_t, int offset) {
    pvlib::location::Location site(lat, lon, 0, pvlib::tools::TimeZone("fixture", offset));
    return site.get_sun_rise_set_transit(utc, "spa", {}, {}, delta_t);
}
using pvlib::pvsystem::ArraySeries;
using pvlib::pvsystem::Values;
pvlib::pvsystem::PVSystem pair_system() {
    using namespace pvlib::pvsystem;
    Array a(FixedMount(0, 180));
    a.temperature_model_parameters = {{"a", -3.47},
                                      {"b", -.0594},
                                      {"deltaT", 3},
                                      {"u_v", 1},
                                      {"noct_installed", 45},
                                      {"noct", 45},
                                      {"module_efficiency", .2}};
    return PVSystem({a, a});
}
using pvlib::location::Location;
using pvlib::modelchain::ModelChain;
using pvlib::pvsystem::Module;
pvlib::pvsystem::PVSystem selection_system() {
    auto s = pair_system();
    for (auto &a : s.arrays)
        a.module_parameters = {{"b", .05}, {"pdc0", 320}, {"gamma_pdc", -.004}};
    s.inverter_parameters = {{"pdc0", 5000}};
    return s;
}
Values xy(const pvlib::scaling::Positions &input) {
    Values flat;
    for (const auto &[x, y] : pvlib::scaling::latlon_to_xy(input)) {
        flat.push_back(x);
        flat.push_back(y);
    }
    return flat;
}
void node(const char *id) { current = id; }

void check_node(const std::string &key, double actual, double expected) {
    if (negative && comparisons == 0)
        expected = std::isfinite(actual) ? infinity : 0;
    ++comparisons;
    // Power optimization can stop on adjacent nearly equal maxima.
    const bool optimized = key == "pvlib.pvsystem.singlediode.i_mp" ||
                           key == "pvlib.pvsystem.singlediode.v_mp" ||
                           key == "pvlib.pvsystem.singlediode.i_xx";
    const double limit = key.find("sun_rise_set_transit_spa") != std::string::npos
                             ? 2e-6
                             : 1e-10 + (optimized ? 1e-7 : 1e-12) * std::abs(expected);
    if (std::isfinite(expected) ? std::abs(actual - expected) <= limit
        : std::isnan(expected)  ? std::isnan(actual)
                                : actual == expected)
        return;
    if (++failures <= 500) {
        std::cerr.precision(17);
        std::cerr << current << " " << key << " got " << actual << " expected " << expected << '\n';
    }
}

template <class T>
void check_series(const char *key, const std::vector<T> &values,
                  std::initializer_list<double> expected) {
    if (values.size() != expected.size())
        throw std::length_error(key);
    std::size_t i = 0;
    for (auto v : expected)
        check_node(key, values[i++], v);
}

template <class Function> void check_rejection(const char *key, Function fn) {
    ++comparisons;
    try {
        fn();
    } catch (const std::invalid_argument &) {
        return;
    } catch (const std::out_of_range &) {
        if (std::string(key) == "missing column" ||
            std::string(key).find("windspeed_powerlaw") != std::string::npos ||
            std::string(key).find("huld") != std::string::npos ||
            std::string(key).find("inland_water_dvoracek") != std::string::npos ||
            std::string(key).find("get_ground_diffuse") != std::string::npos)
            return;
        throw;
    }
    ++failures;
    std::cerr << current << " " << key << " accepted invalid inputs\n";
}

int finish(int expected) {
    std::cout << comparisons << " comparisons, " << failures << " failures\n";
    return comparisons == expected && !failures ? 0 : 1;
}
#include "upstream/cases.inc"
} // namespace

int main(int argc, char **) {
    negative = argc > 1;
    try {
        return replay();
    } catch (const std::exception &error) {
        std::cerr << current << " " << error.what() << '\n';
        return 2;
    }
}
