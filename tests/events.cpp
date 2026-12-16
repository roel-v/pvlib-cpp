#include <pvlib/solarposition.hpp>
#include <pvlib/spa.hpp>
#include "scalar_check.hpp"

int main() {
    using namespace pvlib::solarposition;
    const auto angle = [](double t, double, double lon, double, double eot) {
        return hour_angle(t, lon, eot);
    };
    const auto distance = [](double t, double, double, double, double) {
        return nrel_earthsun_distance(t);
    };
    const auto midnight = [](double t) { return std::floor(t / 86400) * 86400; };
    const auto spa_sunrise = [&](double t, double lat, double lon, double d, double e) {
        return sun_rise_set_transit_spa(t, lat, lon, 64).sunrise - midnight(t);
    };
    const auto spa_sunset = [&](double t, double lat, double lon, double d, double e) {
        return sun_rise_set_transit_spa(t, lat, lon, 64).sunset - midnight(t);
    };
    const auto spa_transit = [&](double t, double lat, double lon, double d, double e) {
        return sun_rise_set_transit_spa(t, lat, lon, 64).transit - midnight(t);
    };
    const auto geo_sunrise = [&](double t, double lat, double lon, double d, double e) {
        return sun_rise_set_transit_geometric(t, lat, lon, d, e).sunrise - midnight(t);
    };
    const auto geo_sunset = [&](double t, double lat, double lon, double d, double e) {
        return sun_rise_set_transit_geometric(t, lat, lon, d, e).sunset - midnight(t);
    };
    const auto geo_transit = [&](double t, double lat, double lon, double d, double e) {
        return sun_rise_set_transit_geometric(t, lat, lon, d, e).transit - midnight(t);
    };
    const auto elevation = [](double t, double lat, double lon, double, double) {
        return ephemeris(t, lat, lon).elevation;
    };
    const auto apparent_elevation = [](double t, double lat, double lon, double, double) {
        return ephemeris(t, lat, lon).apparent_elevation;
    };
    const auto zenith = [](double t, double lat, double lon, double, double) {
        return ephemeris(t, lat, lon).zenith;
    };
    const auto apparent_zenith = [](double t, double lat, double lon, double, double) {
        return ephemeris(t, lat, lon).apparent_zenith;
    };
    const auto azimuth = [](double t, double lat, double lon, double, double) {
        return ephemeris(t, lat, lon).azimuth;
    };
    const auto solar_time = [](double t, double lat, double lon, double, double) {
        return ephemeris(t, lat, lon).solar_time;
    };
#include "data/events/cases.inc"
    try {
        pvlib::spa::transit_sunrise_sunset(1, 0, 0, 67);
        return 2;
    } catch (const std::invalid_argument &) {
    }
    return report(14, 630);
}
