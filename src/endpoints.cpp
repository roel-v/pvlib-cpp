// pvlib-python 0.16.1 iotools (LICENSE.pvlib)
#include "provider_internal.hpp"
#include <algorithm>
#include <cmath>
#include <pvlib/dates.hpp>
namespace pvlib::iotools {
using namespace service;

namespace {
Weather nsrdb(const Transport &send, double lat, double lon, std::string key, std::string email,
              std::string year, const PsmOptions &opt, std::string variant, bool leap) {
    static const Parameters map{{"temp_air", "air_temperature"},
                                {"temp_dew", "dew_point"},
                                {"ghi_clear", "clearsky_ghi"},
                                {"dhi_clear", "clearsky_dhi"},
                                {"dni_clear", "clearsky_dni"},
                                {"solar_zenith", "solar_zenith_angle"},
                                {"pressure", "surface_pressure"},
                                {"albedo", "surface_albedo"},
                                {"precipitable_water", "total_precipitable_water"}};
    std::string attrs;
    for (auto &x : opt.parameters) {
        if (!attrs.empty())
            attrs += ",";
        attrs += map.count(x) ? map.at(x) : x;
    }
    std::ostringstream wkt;
    wkt.imbue(std::locale::classic());
    wkt.precision(4);
    wkt << std::fixed << "POINT(" << lon << " " << lat << ")";
    Request r;
    r.url =
        "https://developer.nlr.gov/api/nsrdb/v2/solar/nsrdb-" + variant + "-v4-0-0-download.csv";
    r.timeout = opt.timeout;
    r.params = {{"api_key", key},
                {"full_name", opt.full_name},
                {"email", email},
                {"affiliation", opt.affiliation},
                {"reason", "pvlib python"},
                {"mailing_list", "false"},
                {"wkt", wkt.str()},
                {"names", year},
                {"attributes", attrs},
                {"leap_day", opt.leap_day.value_or(leap) ? "true" : "false"},
                {"utc", opt.utc ? "true" : "false"},
                {"interval", std::to_string(opt.time_step)}};
    std::istringstream input(fetch(send, r));
    return read_nsrdb_psm4(input, opt.map_variables);
}
Request pvgis(double lat, double lon, std::string endpoint, Parameters options = {}) {
    options["lat"] = decimal(lat);
    options["lon"] = decimal(lon);
    options.emplace("outputformat", "json");
    return {"https://re.jrc.ec.europa.eu/api/" + endpoint, options};
}
} // namespace
Weather get_nsrdb_psm4_aggregated(const Transport &send, double lat, double lon, std::string key,
                                  std::string email, std::string year, PsmOptions options) {
    return nsrdb(send, lat, lon, key, email, year, options, "GOES-aggregated", true);
}
Weather get_nsrdb_psm4_conus(const Transport &send, double lat, double lon, std::string key,
                             std::string email, std::string year, PsmOptions options) {
    return nsrdb(send, lat, lon, key, email, year, options, "GOES-conus", true);
}
Weather get_nsrdb_psm4_full_disc(const Transport &send, double lat, double lon, std::string key,
                                 std::string email, std::string year, PsmOptions options) {
    return nsrdb(send, lat, lon, key, email, year, options, "GOES-full-disc", true);
}
Weather get_nsrdb_psm4_polar(const Transport &send, double lat, double lon, std::string key,
                             std::string email, std::string year, PsmOptions options) {
    return nsrdb(send, lat, lon, key, email, year, options, "polar", true);
}
Weather get_nsrdb_psm4_polar_tmy(const Transport &send, double lat, double lon, std::string key,
                                 std::string email, std::string year, PsmOptions options) {
    return nsrdb(send, lat, lon, key, email, year, options, "polar-tmy", false);
}
Weather get_nsrdb_psm4_tmy(const Transport &send, double lat, double lon, std::string key,
                           std::string email, std::string year, PsmOptions options) {
    return nsrdb(send, lat, lon, key, email, year, options, "GOES-tmy", false);
}
Weather read_midc_raw_data_from_nrel(const Transport &send, std::string site, std::string start,
                                     std::string end, const Parameters &mapping) {
    auto date = [](std::string s) {
        s = s.substr(0, 10);
        s.erase(std::remove(s.begin(), s.end(), '-'), s.end());
        return s;
    };
    std::istringstream in(
        fetch(send, {"https://midcdmz.nlr.gov/apps/data_api.pl",
                     {{"site", site}, {"begin", date(start)}, {"end", date(end)}}}));
    return read_midc(in, mapping, true);
}
Weather get_pvgis_hourly(const Transport &send, double lat, double lon, double az,
                         Parameters options, bool map) {
    auto r = pvgis(lat, lon, "seriescalc", options);
    r.params.insert({{"angle", "0"},
                     {"aspect", decimal(az - 180)},
                     {"pvcalculation", "0"},
                     {"pvtechchoice", "crystSi"},
                     {"mountingplace", "free"},
                     {"trackingtype", "0"},
                     {"components", "1"},
                     {"usehorizon", "1"},
                     {"optimalangles", "0"},
                     {"optimalinclination", "0"},
                     {"loss", "0"}});
    std::istringstream in(fetch(send, r));
    return read_pvgis_hourly(in, r.params.at("outputformat"), map);
}
Weather get_pvgis_tmy(const Transport &send, double lat, double lon, Parameters options,
                      std::optional<int> roll, std::optional<int> year, bool map) {
    auto r = pvgis(lat, lon, "tmy", options);
    std::istringstream in(fetch(send, r));
    auto t = read_pvgis_tmy(in, r.params.at("outputformat"), map);
    if (year || roll) {
        int h = roll.value_or(0);
        if (h < -12 || h > 14)
            throw std::invalid_argument("Zone offset");
        for (auto &x : t.utc) {
            auto d = tools::TimeZone{}.local(double(x) + t.offset_seconds);
            x = epoch(year.value_or(1990), d.month, d.day, d.hour, d.minute, d.second) - 3600 * h;
        }
        t.offset_seconds = 3600 * h;
        if (!t.rows.empty()) {
            auto n = static_cast<int>(t.rows.size());
            std::rotate(t.rows.begin(), t.rows.begin() + ((n - h % n) % n), t.rows.end());
        }
    }
    return t;
}
Weather get_pvgis_horizon(const Transport &send, double lat, double lon) {
    auto j = parse_json(fetch(send, pvgis(lat, lon, "printhorizon")));
    Weather t;
    t.nested_meta = json_property(j.at("meta"));
    t.columns = {"horizon_azimuth", "horizon_elevation"};
    for (const auto &pair : j.at("outputs").at("horizon_profile")) {
        double az = pair.at("A").get<double>() + 180;
        if (az < 360)
            t.rows.push_back({az, json_value(pair.at("H_hor"))});
    }
    return t;
}
} // namespace pvlib::iotools
