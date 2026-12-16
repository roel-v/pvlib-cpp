#include <pvlib/pvlib.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {
using namespace pvlib::solarposition;
struct Case {
    int id, options;
    double seconds, latitude, longitude, altitude, delta_t;
    SolarPosition expected;
};

constexpr Case cases[] = {
#include "data/spa/cases.inc"
};
static_assert(cases[1].seconds == 0);
constexpr Case grid[] = {
#include "data/spa/grid.inc"
};
static_assert(grid[0].seconds == -2208988800.0);
static_assert(sizeof(cases)/sizeof(Case) == 19 && sizeof(grid)/sizeof(Case) == 1800);

constexpr double radians = 3.14159265358979323846 / 180;
struct Direction { double east, north, up; };

Direction direction(SolarPosition p) {
    const double z = p.zenith*radians, a = p.azimuth*radians;
    return {std::sin(z)*std::sin(a), std::sin(z)*std::cos(a), std::cos(z)};
}

struct Metric {
    const char* name;
    double limit;
    double worst = -1;
    std::string at{};

    bool check(double error, const std::string& row) {
        if (error > worst) {
            worst = error;
            at = row;
        }
        if (std::isfinite(error) && error <= limit) return true;
        std::cerr << row << ' ' << name << " error " << error << " deg\n";
        return false;
    }
};

Metric zenith{"zenith", 1e-7}, elevation{"elevation", 1e-7},
       azimuth{"wrapped azimuth away from vertical", 1e-6}, separation{"direction", 1e-7};

bool valid(SolarPosition p) {
    return p.zenith >= 0 && p.zenith <= 180 && p.elevation >= -90 && p.elevation <= 90
        && p.azimuth >= 0 && p.azimuth < 360;
}

bool check(const Case& c, const std::string& row) {
    const auto [id, options, t, lat, lon, alt, dt, expected] = c;
    if (options < 0 || options > 2 || (options == 0 && alt != 0) || (options < 2 && dt != 67))
        return false;
    const auto actual = options == 0 ? get_solarposition(t, lat, lon)
                      : options == 1 ? get_solarposition(t, lat, lon, alt)
                                     : get_solarposition(t, lat, lon, alt, dt);
    if (!valid(actual) || !valid(expected)) {
        std::cerr << row << " invalid angle\n";
        return false;
    }
    const auto a = direction(actual), b = direction(expected);
    // Chord length retains precision when the dot product rounds to one.
    const double chord = std::hypot(a.east-b.east, a.north-b.north, a.up-b.up);
    bool ok = separation.check(2*std::asin(std::min(1.0, chord/2))/radians, row);
    ok &= zenith.check(std::abs(actual.zenith-expected.zenith), row);
    ok &= elevation.check(std::abs(actual.elevation-expected.elevation), row);
    if (std::hypot(b.east, b.north) > 0.1)
        ok &= azimuth.check(std::abs(std::remainder(actual.azimuth-expected.azimuth, 360)), row);
    return ok;
}
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--wrong") {
        auto wrong = cases[3];
        wrong.expected.azimuth += 90;
        return check(wrong, "near zenith") ? 0 : 1;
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
    for (const auto* metric : {&zenith, &elevation, &azimuth, &separation})
        std::cout << metric->name << " max " << metric->worst << " deg at " << metric->at << '\n';
    return ok ? 0 : 1;
}
