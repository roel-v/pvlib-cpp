// Adapted from pvlib-python 0.16.1 location.py (LICENSE.pvlib)
#include <pvlib/location.hpp>
#include <pvlib/weather.hpp>
namespace pvlib::location {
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
} // namespace pvlib::location
