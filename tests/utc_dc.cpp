#include <pvlib/pvlib.hpp>
#include <cmath>
#include <iostream>
#include <map>
#include <string>

namespace {
struct Expected {
    double zenith, azimuth, kt, dni, dhi;
    double direct, sky, ground, diffuse, global, cell, effective, dc;
};

struct Case {
    int id;
    bool custom;
    double seconds, latitude, longitude, tilt, facing, ghi, air, wind, factor;
    int day;
    Expected expected;
};

constexpr Case cases[] = {
#include "data/utc_dc/cases.inc"
};
constexpr Case grid[] = {
#include "data/utc_dc/grid.inc"
};
static_assert(sizeof(cases)/sizeof(Case) == 12 && sizeof(grid)/sizeof(Case) == 320);

// Fixtures use post-epoch UTC. Avoid local timezone, DST and rounding at midnight.
int utc_day(double seconds) {
    int days = static_cast<int>(std::floor(seconds / 86400));
    for (int year = 1970; ; ++year) {
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        const int length = leap ? 366 : 365;
        if (days < length) return days + 1;
        days -= length;
    }
}

struct Worst {
    double error = -1;
    std::string row;
};
std::map<std::string, Worst> errors;

bool check(const Case& c, const std::string& row) {
    using namespace pvlib;
    const auto& e = c.expected;
    bool ok = true;
    auto compare = [&](const char* field, double actual, double expected, double limit = 1e-7) {
        const double error = std::abs(actual - expected);
        auto& worst = errors[field];
        if (error > worst.error) worst = {error, row};
        if (!std::isfinite(error) || error > limit) {
            std::cerr << row << ' ' << field << " expected " << expected
                      << " got " << actual << '\n';
            ok = false;
        }
    };

    const int day = utc_day(c.seconds);
    compare("day", day, c.day, 0);
    const auto sun = c.custom
        ? solarposition::get_solarposition(c.seconds, c.latitude, c.longitude, 1500, 69.2)
        : solarposition::get_solarposition(c.seconds, c.latitude, c.longitude);
    compare("zenith", sun.zenith, e.zenith);
    // Haversine separation in degrees remains well conditioned near vertical.
    constexpr double rad = 3.14159265358979323846 / 180;
    const double dz = std::sin((sun.zenith - e.zenith)*rad/2);
    const double da = std::sin((sun.azimuth - e.azimuth)*rad/2);
    const double h = dz*dz + std::sin(sun.zenith*rad)*std::sin(e.zenith*rad)*da*da;
    compare("direction", 2*std::asin(std::sqrt(h))/rad, 0);

    const auto split = irradiance::erbs(c.ghi, sun.zenith, day);
    compare("kt", split.kt, e.kt, 1e-10);
    compare("dni", split.dni, e.dni);
    compare("dhi", split.dhi, e.dhi);
    const auto plane = c.custom
        ? irradiance::get_total_irradiance(c.tilt, c.facing, sun.zenith, sun.azimuth,
                                           split.dni, c.ghi, split.dhi, .6)
        : irradiance::get_total_irradiance(c.tilt, c.facing, sun.zenith, sun.azimuth,
                                           split.dni, c.ghi, split.dhi);
    compare("poa_direct", plane.poa_direct, e.direct);
    compare("poa_sky_diffuse", plane.poa_sky_diffuse, e.sky);
    compare("poa_ground_diffuse", plane.poa_ground_diffuse, e.ground);
    compare("poa_diffuse", plane.poa_diffuse, e.diffuse);
    compare("poa_global", plane.poa_global, e.global);

    const double cell = c.custom
        ? temperature::pvsyst_cell(plane.poa_global, c.air, c.wind, 22, 6, .2, .95)
        : temperature::pvsyst_cell(plane.poa_global, c.air, c.wind);
    const double effective = c.factor * plane.poa_global;
    const double dc = c.custom ? pvsystem::pvwatts_dc(effective, cell, 520, -.003, 20)
                               : pvsystem::pvwatts_dc(effective, cell, 400, -.004);
    compare("cell", cell, e.cell);
    compare("effective", effective, e.effective);
    compare("dc", dc, e.dc);
    return ok;
}
}

int main(int argc, char** argv) {
    std::cerr.precision(17);
    if (argc == 2 && std::string(argv[1]) == "--wrong") {
        auto wrong = cases[0];
        wrong.expected.dc += 1;
        return check(wrong, "wrong DC") ? 0 : 1;
    }
    bool ok = true;
    auto run = [&](const std::string& name, const auto& rows) {
        int index = 0;
        for (const auto& c : rows) {
            if (c.id != index++) {
                std::cerr << name << " row order changed\n";
                ok = false;
            }
            ok &= check(c, name + "/" + std::to_string(c.id));
        }
    };
    run("cases", cases);
    run("grid", grid);
    for (const auto& [field, worst] : errors)
        std::cout << field << " max abs " << worst.error << " at " << worst.row << '\n';
    return ok ? 0 : 1;
}
