#pragma once
#include <pvlib/clearsky.hpp>
#include <pvlib/solarposition.hpp>
#include <optional>
#include <string_view>
#include <pvlib/dates.hpp>
namespace pvlib::iotools {
struct Weather;
}
namespace pvlib::location {
double lookup_altitude(std::istream &grid, double latitude, double longitude);
struct Airmass {
    double airmass_relative, airmass_absolute;
};
struct Location {
    double latitude, longitude, altitude;
    std::string name;
    Location(double lat, double lon, double altitude, tools::TimeZone zone = {},
             std::string name = {});
    // Fixed hours east of UTC. Pass a TimeZone with transitions for daylight saving.
    Location(double lat, double lon, double altitude, double hours, std::string name = {});
    Location(double lat, double lon, std::istream &altitude_grid, tools::TimeZone zone = {},
             std::string name = {});
    static Location from_tmy(const iotools::Weather &data);
    static Location from_epw(const iotools::Weather &data);
    const tools::TimeZone &tz() const { return zone_; }
    void tz(tools::TimeZone zone) { zone_ = std::move(zone); }
    void tz(double hours);
    const tools::TimeZone &pytz() const { return zone_; }
    spa::Position get_solarposition(double utc, std::optional<double> pressure = {},
                                    double temperature = 12, double delta_t = 67) const;
    Airmass get_airmass(const spa::Position &p, std::string_view model = "kastenyoung1989") const;
    Airmass get_airmass(double utc, std::string_view model = "kastenyoung1989") const;
    std::optional<clearsky::Monthly> linke;
    irradiance::Components get_clearsky(double utc, std::string_view model = "ineichen",
                                        std::optional<double> turbidity = {},
                                        std::optional<double> pressure = {}, double aod700 = .1,
                                        double water = 1, std::optional<double> extra = {},
                                        std::optional<spa::Position> position = {},
                                        std::optional<double> absolute = {},
                                        bool enhancement = false, bool interpolate = true) const;
    spa::Events get_sun_rise_set_transit(double utc, std::string_view method = "spa",
                                         std::optional<double> declination = {},
                                         std::optional<double> equation_of_time = {},
                                         double delta_t = 67) const;

  private:
    tools::TimeZone zone_;
};
} // namespace pvlib::location
