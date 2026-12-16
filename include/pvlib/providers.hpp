#pragma once
#include <array>
#include <pvlib/weather.hpp>
#include <functional>
#include <chrono>
#include <optional>
#include <stdexcept>
namespace pvlib::iotools {
using Parameters = std::map<std::string, std::string>;
// Caller supplies network access. Do not log request fields containing secrets.
struct Request {
    std::string url;
    Parameters params, headers;
    std::string method = "GET", body;
    double timeout = 30;
};
struct Response {
    int status;
    std::string body;
};
using Transport = std::function<Response(const Request &)>;
struct ProviderError : std::runtime_error {
    int status;
    explicit ProviderError(int code)
        : std::runtime_error("Provider error " + std::to_string(code)), status(code) {}
};
Weather get_solcast_live(const Transport &, double latitude, double longitude,
                         const std::string &api_key, bool map_variables = true,
                         Parameters options = {});
Weather get_solcast_forecast(const Transport &, double latitude, double longitude,
                             const std::string &api_key, bool map_variables = true,
                             Parameters options = {});
Weather get_solcast_historic(const Transport &, double latitude, double longitude,
                             const std::string &api_key, bool map_variables = true,
                             Parameters options = {});
Weather get_solcast_tmy(const Transport &, double latitude, double longitude,
                        const std::string &api_key, bool map_variables = true,
                        Parameters options = {});
Weather get_cams(const Transport &, double latitude, double longitude, std::string start,
                 std::string end, std::string email, std::string identifier = "mcclear",
                 double altitude = -999, std::string step = "1h", std::string time_ref = "UT",
                 bool verbose = false, bool integrated = false, std::string label = "",
                 bool map_variables = true, double timeout = 30);

struct PsmOptions {
    Strings parameters{
        "air_temperature",  "dew_point",      "dhi",       "dni", "ghi", "surface_albedo",
        "surface_pressure", "wind_direction", "wind_speed"};
    std::string full_name = "pvlib python", affiliation = "pvlib python";
    std::optional<bool> leap_day;
    bool utc = false, map_variables = true;
    int time_step = 60;
    double timeout = 30;
};
Weather get_nsrdb_psm4_aggregated(const Transport &send, double lat, double lon, std::string key,
                                  std::string email, std::string year, PsmOptions options = {});
Weather get_nsrdb_psm4_conus(const Transport &send, double lat, double lon, std::string key,
                             std::string email, std::string year, PsmOptions options = {});
Weather get_nsrdb_psm4_full_disc(const Transport &send, double lat, double lon, std::string key,
                                 std::string email, std::string year, PsmOptions options = {});
Weather get_nsrdb_psm4_polar(const Transport &send, double lat, double lon, std::string key,
                             std::string email, std::string year, PsmOptions options = {});
Weather get_nsrdb_psm4_polar_tmy(const Transport &send, double lat, double lon, std::string key,
                                 std::string email, std::string year = "tmy",
                                 PsmOptions options = {});
Weather get_nsrdb_psm4_tmy(const Transport &send, double lat, double lon, std::string key,
                           std::string email, std::string year = "tmy", PsmOptions options = {});
Weather read_midc_raw_data_from_nrel(const Transport &, std::string site, std::string start,
                                     std::string end, const Parameters &mapping = {});
Weather get_pvgis_hourly(const Transport &, double lat, double lon, double surface_azimuth = 180,
                         Parameters options = {}, bool map_variables = true);
Weather get_pvgis_tmy(const Transport &, double lat, double lon, Parameters options = {},
                      std::optional<int> roll = {}, std::optional<int> year = 1990,
                      bool map_variables = true);
Weather get_pvgis_horizon(const Transport &, double lat, double lon);

Weather get_solrad(const Transport &, std::string station, std::string start, std::string end);
Weather get_surfrad(const Transport &, std::string station, std::string start, std::string end,
                    bool map = true);
Weather get_srml(const Transport &, std::string station, std::string start, std::string end,
                 std::string type = "PO", bool map = true);
Weather get_bsrn(const Transport &, std::string station, std::string start, std::string end,
                 Strings logical_records = {"0100"});
Weather get_nasa_power(const Transport &, double lat, double lon, std::string start,
                       std::string end,
                       Strings variables = {"dni", "dhi", "ghi", "temp_air", "wind_speed"},
                       bool map = true, Parameters options = {});

Weather get_acis_prism(const Transport &, double lat, double lon, std::string start,
                       std::string end, bool map = true);
Weather get_acis_mpe(const Transport &, double lat, double lon, std::string start, std::string end,
                     bool map = true);
Weather get_acis_nrcc(const Transport &, double lat, double lon, std::string start, std::string end,
                      std::string grid, bool map = true);
Weather get_acis_station_data(const Transport &, std::string station, std::string start,
                              std::string end, double trace = .001, bool map = true);
Weather get_acis_available_stations(const Transport &, std::array<double, 2> latitude,
                                    std::array<double, 2> longitude, std::string start = "",
                                    std::string end = "");

Weather get_meteonorm_forecast_basic(const Transport &send, double lat, double lon,
                                     std::string start, std::string end, std::string key,
                                     Parameters options = {}, bool map = true);
Weather get_meteonorm_forecast_precision(const Transport &send, double lat, double lon,
                                         std::string start, std::string end, std::string key,
                                         Parameters options = {}, bool map = true);
Weather get_meteonorm_observation_realtime(const Transport &send, double lat, double lon,
                                           std::string start, std::string end, std::string key,
                                           Parameters options = {}, bool map = true);
Weather get_meteonorm_observation_training(const Transport &send, double lat, double lon,
                                           std::string start, std::string end, std::string key,
                                           Parameters options = {}, bool map = true);
Weather get_meteonorm_tmy(const Transport &send, double lat, double lon, std::string key,
                          Parameters options = {}, bool map = true);
Weather get_solargis(const Transport &, double lat, double lon, std::string start, std::string end,
                     Strings variables, std::string key, std::string resolution,
                     std::string label = "CENTER", std::string zone = "GMT+00", bool terrain = true,
                     bool map = true);
struct AnywhereOptions {
    std::string start, end, source = "SolarAnywhereLatest", missing = "FillAverage";
    int interval = 60;
    double resolution = .01, timeout = 300;
    bool dynamics = false, map = true;
    std::optional<int> probability;
    Strings fields{"StartTime",
                   "ObservationTime",
                   "EndTime",
                   "GlobalHorizontalIrradiance_WattsPerMeterSquared",
                   "DirectNormalIrradiance_WattsPerMeterSquared",
                   "DiffuseHorizontalIrradiance_WattsPerMeterSquared",
                   "AmbientTemperature_DegreesC",
                   "WindSpeed_MetersPerSecond",
                   "Albedo_Unitless",
                   "DataVersion"};
};
Weather get_solaranywhere(const Transport &, double lat, double lon, std::string key,
                          AnywhereOptions options = {});

// UTC dates for ERA5. The final transport response supplies the first CSV member of the ZIP.
Weather get_era5(const Transport &, double lat, double lon, std::string start, std::string end,
                 Strings variables, std::string key, bool map = true, double timeout = 60);
// Budget covers job status requests and waits only. Submission and download use request_timeout.
struct Era5Polling {
    using Clock = std::chrono::steady_clock;
    double request_timeout = 60; // seconds
    std::optional<std::chrono::milliseconds> budget;
    std::function<Clock::time_point()> now = Clock::now;
    std::function<void(std::chrono::milliseconds)> wait; // empty uses sleep_for
};
Weather get_era5_with_polling(const Transport &, double lat, double lon, std::string start,
                              std::string end, Strings variables, std::string key,
                              const Era5Polling &, bool map = true);
// UTC ISO strings. Pass an existing Earthdata bearer token.
Weather get_merra2(const Transport &, double lat, double lon, std::string start, std::string end,
                   std::string token, Strings datasets, Strings variables, bool map = true);
} // namespace pvlib::iotools
