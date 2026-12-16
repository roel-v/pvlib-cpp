// Adapted from pvlib-python 0.16.1 location.py
#include <pvlib/location.hpp>
#include <pvlib/atmosphere.hpp>
#include <cmath>
namespace pvlib::location {
double lookup_altitude(std::istream &grid, double lat, double lon) {
    auto [i, j] = clearsky::linke_index(lat, lon);
    grid.seekg(i * 4320 + j, std::ios::beg);
    int value = grid.get();
    if (value < 0)
        throw std::runtime_error("Altitude grid");
    return value == 255 ? 0 : value * 28 - 450;
}
Location::Location(double lat, double lon, double alt, tools::TimeZone zone, std::string label)
    : latitude(lat), longitude(lon), altitude(alt), name(std::move(label)), zone_(std::move(zone)) {
}
Location::Location(double lat, double lon, double alt, double h, std::string label)
    : Location(lat, lon, alt, tools::TimeZone{}, std::move(label)) {
    tz(h);
}
Location::Location(double lat, double lon, std::istream &grid, tools::TimeZone zone,
                   std::string label)
    : Location(lat, lon, lookup_altitude(grid, lat, lon), std::move(zone), std::move(label)) {}
void Location::tz(double hours) {
    if (hours != std::floor(hours) || hours < -12 || hours > 14)
        throw std::invalid_argument("Whole-hour zone");
    zone_ = tools::TimeZone(std::string("Etc/GMT") + (hours <= 0 ? "+" : "") +
                                std::to_string(-int(hours)),
                            int(hours) * 3600);
}
namespace {
Location metadata(const iotools::Weather &data, const char *key) {
    auto &m = data.meta;
    return Location(iotools::number(m.at("latitude")), iotools::number(m.at("longitude")),
                    iotools::number(m.at("altitude")), iotools::number(m.at("TZ")),
                    std::get<std::string>(m.at(key)));
}
} // namespace
Location Location::from_epw(const iotools::Weather &data) { return metadata(data, "city"); }
Location Location::from_tmy(const iotools::Weather &data) {
    return metadata(data, data.meta.count("City") ? "City" : "Name");
}
spa::Position Location::get_solarposition(double utc, std::optional<double> pressure,
                                          double temperature, double dt) const {
    return solarposition::spa_python(utc, latitude, longitude, altitude,
                                     pressure.value_or(atmosphere::alt2pres(altitude)), temperature,
                                     dt);
}
Airmass Location::get_airmass(const spa::Position &p, std::string_view model) const {
    bool geometric = model == "young1994" || model == "youngirvine1967";
    auto relative =
        atmosphere::get_relative_airmass(geometric ? p.zenith : p.apparent_zenith, model);
    return {relative, atmosphere::get_absolute_airmass(relative, atmosphere::alt2pres(altitude))};
}
Airmass Location::get_airmass(double utc, std::string_view model) const {
    return get_airmass(get_solarposition(utc), model);
}
irradiance::Components
Location::get_clearsky(double t, std::string_view model, std::optional<double> turbidity,
                       std::optional<double> pressure, double aod, double water,
                       std::optional<double> extra, std::optional<spa::Position> position,
                       std::optional<double> absolute, bool enhance, bool interpolate) const {
    auto now = tools::TimeZone{}.local(t);
    int day = tools::day_of_year(now);
    double flux = extra.value_or(irradiance::get_extra_radiation(day));
    auto p = position ? *position : get_solarposition(t, pressure);
    if (model == "haurwitz")
        return {clearsky::haurwitz(p.apparent_zenith), NAN, NAN};
    if (model == "simplified_solis")
        return clearsky::simplified_solis(p.apparent_elevation, aod, water,
                                          pressure.value_or(atmosphere::alt2pres(altitude)), flux);
    if (model != "ineichen")
        throw std::invalid_argument("Clear sky model");
    if (!turbidity) {
        if (!linke)
            throw std::invalid_argument("Supply Linke turbidity or monthly cell");
        turbidity = clearsky::lookup_linke_turbidity(*linke, now.year, day, interpolate);
    }
    return clearsky::ineichen(p.apparent_zenith, absolute.value_or(get_airmass(p).airmass_absolute),
                              *turbidity, altitude, flux, enhance);
}
spa::Events Location::get_sun_rise_set_transit(double t, std::string_view model,
                                               std::optional<double> dec, std::optional<double> eot,
                                               double dt) const {
    auto local = zone_.local(t);
    double date = tools::localize_to_utc({local.year, local.month, local.day});
    if (model == "spa")
        return solarposition::sun_rise_set_transit_spa(date, latitude, longitude, dt);
    if (model == "geometric" && dec && eot)
        return solarposition::sun_rise_set_transit_geometric(date, latitude, longitude, *dec, *eot);
    throw std::invalid_argument("Event model or missing geometric inputs");
}
} // namespace pvlib::location
