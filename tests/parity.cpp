#include <pvlib/pvlib.hpp>
#include <cmath>
#include <iostream>
#include <map>
#include <string>

namespace {
using namespace pvlib::irradiance;
using pvlib::temperature::pvsyst_cell;
using pvlib::pvsystem::pvwatts_dc;

struct Worst {
    double error = -1;
    std::string row;
};
std::map<std::string, Worst> errors;
std::map<std::string, int> counts;
bool failed = false;

void compare(const std::string& field, const std::string& row, double actual, double expected) {
    const bool ratio = field == "kt" || field == "clearness_index" || field == "aoi_projection";
    const double limit = (ratio ? 1e-12 : 1e-9) + 1e-12 * std::abs(expected);
    const double error = std::abs(actual - expected);
    if (!std::isfinite(expected) || !std::isfinite(actual) || error > limit) {
        std::cerr << row << ' ' << field << " expected " << expected << " got " << actual << '\n';
        failed = true;
    }
    auto& worst = errors[field];
    if (error > worst.error) worst = {error, row};
}

std::string identify(const std::string& name, int id) {
    if (counts[name]++ != id) {
        std::cerr << "Unexpected row in " << name << ' ' << id << '\n';
        failed = true;
    }
    return name + "/" + std::to_string(id);
}

void check(const std::string& name, int id, double a, double e) {
    compare(name, identify(name, id), a, e);
}

void check(const std::string& name, int id, Erbs a, Erbs e) {
    const auto row = identify(name, id);
    compare("dni", row, a.dni, e.dni);
    compare("dhi", row, a.dhi, e.dhi);
    compare("kt", row, a.kt, e.kt);
}

void check(const std::string& name, int id, Poa a, Poa e) {
    const auto row = identify(name, id);
    compare("poa_global", row, a.poa_global, e.poa_global);
    compare("poa_direct", row, a.poa_direct, e.poa_direct);
    compare("poa_diffuse", row, a.poa_diffuse, e.poa_diffuse);
    compare("poa_sky_diffuse", row, a.poa_sky_diffuse, e.poa_sky_diffuse);
    compare("poa_ground_diffuse", row, a.poa_ground_diffuse, e.poa_ground_diffuse);
}

struct Chain {
    int id, day;
    double zenith, azimuth, tilt, facing, ghi, air, factor, global, cell, dc;
};

void run(const char* set, const Chain& c) {
    const auto row = identify(set, c.id);
    const auto sun = erbs(c.ghi, c.zenith, c.day);
    const auto plane = get_total_irradiance(c.tilt, c.facing, c.zenith, c.azimuth,
                                            sun.dni, c.ghi, sun.dhi);
    const double cell = pvsyst_cell(plane.poa_global, c.air);
    const double dc = pvwatts_dc(c.factor * plane.poa_global, cell, 400, -0.004);
    compare("poa_global", row, plane.poa_global, c.global);
    compare("pvsyst_cell", row, cell, c.cell);
    compare("pvwatts_dc", row, dc, c.dc);
}
}

int main(int argc, char** argv) {
    std::cerr.precision(17);
    if (argc == 2 && std::string(argv[1]) == "--wrong") {
        check("pvwatts_dc", 0, pvwatts_dc(1000, 25, 400, -.004), 401);
        return failed ? 1 : 0;
    }
#include "data/vectors/scalar.inc"
    constexpr Chain examples[] = {
#include "data/vectors/chain.inc"
    };
    constexpr Chain grid[] = {
#include "data/vectors/grid.inc"
    };
    for (const auto& c : examples) run("chain", c);
    for (const auto& c : grid) run("grid", c);
    const std::map<std::string, int> required{
        {"get_extra_radiation", 5}, {"clearness_index", 6}, {"erbs", 19},
        {"aoi_projection", 6}, {"beam_component", 7}, {"isotropic", 4},
        {"get_ground_diffuse", 4}, {"get_total_irradiance", 7}, {"pvsyst_cell", 6},
        {"pvwatts_dc", 5}, {"chain", 3}, {"grid", 768}};
    if (counts != required) {
        std::cerr << "Fixture coverage changed\n";
        return 2;
    }
    for (const auto& [field, worst] : errors)
        std::cout << field << " max abs " << worst.error << " at " << worst.row << '\n';
    return failed ? 1 : 0;
}
