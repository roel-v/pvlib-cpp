// pvlib-python 0.16.1 iotools (LICENSE.pvlib)
#include "provider_internal.hpp"
#include "ascii.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
namespace pvlib::iotools {
using namespace service;

namespace {
#include "station_tables.inc"
const Mapping meteo{{"global_horizontal_irradiance", "ghi"},
                    {"diffuse_horizontal_irradiance", "dhi"},
                    {"direct_normal_irradiance", "dni"},
                    {"direct_horizontal_irradiance", "bhi"},
                    {"global_clear_sky_irradiance", "ghi_clear"},
                    {"diffuse_clear_sky_irradiance", "dhi_clear"},
                    {"direct_normal_clear_sky_irradiance", "dni_clear"},
                    {"direct_horizontal_clear_sky_irradiance", "bhi_clear"},
                    {"diffuse_tilted_irradiance", "poa_diffuse"},
                    {"direct_tilted_irradiance", "poa_direct"},
                    {"global_tilted_irradiance", "poa"},
                    {"temperature", "temp_air"},
                    {"dew_point_temperature", "temp_dew"}};
Weather meteorology(const Transport &send, double lat, double lon, std::string start,
                    std::string end, std::string key, Parameters params, bool map,
                    std::string endpoint) {
    auto date = [](std::string s) {
        if (s.size() == 10 && s[4] == '-' && s[7] == '-')
            s += "T00:00:00Z";
        return s;
    };
    params.insert({{"lat", decimal(lat)},
                   {"lon", decimal(lon)},
                   {"parameters", "all"},
                   {"surface_tilt", "0"},
                   {"surface_azimuth", "180"},
                   {"horizon", "auto"},
                   {"response_format", "json"}});
    if (endpoint == "climate/tmy")
        params.insert({{"frequency", "1_hour"},
                       {"situation", "open"},
                       {"turbidity", "auto"},
                       {"clear_sky_radiation_model", "esra"}});
    else {
        params["start"] = date(start);
        params["end"] = date(end);
        if (endpoint != "forecast/basic")
            params.emplace("frequency", "15_minutes");
    }
    std::istringstream variables(params.at("parameters"));
    std::string x, keys;
    while (std::getline(variables, x, ',')) {
        for (auto &[a, b] : meteo)
            if (x == b) {
                x = a;
                break;
            }
        if (!keys.empty())
            keys += ',';
        keys += x;
    }
    params["parameters"] = keys;
    auto doc = parse_json(fetch(send, {"https://api.meteonorm.com/v1/" + endpoint,
                                       params,
                                       {{"Authorization", "Bearer " + key}}}));
    Weather t;
    auto &values = doc.at("values");
    auto &meta = doc.at("meta");
    for (const auto &[k, value] : meta.items())
        t.meta[map && k == "lat"   ? "latitude"
               : map && k == "lon" ? "longitude"
                                   : k] = json_value(value);
    for (const auto &[k, column] : values.items())
        if (!column.empty())
            t.columns.push_back(k);
    const auto &starts = doc.at("start_times");
    const auto &ends = doc.at("end_times");
    for (size_t i = 0; i < starts.size(); ++i) {
        auto a = timestamp(starts.at(i).get<std::string>()),
             b = timestamp(ends.at(i).get<std::string>());
        t.utc.push_back((a + b) / 2);
        auto &row = t.rows.emplace_back();
        for (auto &k : t.columns)
            row.push_back(json_value(values.at(k).at(i)));
    }
    t.nested_meta = json_property(meta);
    t.nested_meta.children["start_times"] = json_property(starts);
    t.nested_meta.children["end_times"] = json_property(ends);
    if (map)
        rename(t, meteo);
    return t;
}
} // namespace
Weather get_meteonorm_forecast_basic(const Transport &send, double lat, double lon,
                                     std::string start, std::string end, std::string key,
                                     Parameters options, bool map) {
    return meteorology(send, lat, lon, start, end, key, options, map, "forecast/basic");
}
Weather get_meteonorm_forecast_precision(const Transport &send, double lat, double lon,
                                         std::string start, std::string end, std::string key,
                                         Parameters options, bool map) {
    return meteorology(send, lat, lon, start, end, key, options, map, "forecast/precision");
}
Weather get_meteonorm_observation_realtime(const Transport &send, double lat, double lon,
                                           std::string start, std::string end, std::string key,
                                           Parameters options, bool map) {
    return meteorology(send, lat, lon, start, end, key, options, map, "observation/realtime");
}
Weather get_meteonorm_observation_training(const Transport &send, double lat, double lon,
                                           std::string start, std::string end, std::string key,
                                           Parameters options, bool map) {
    return meteorology(send, lat, lon, start, end, key, options, map, "observation/training");
}
Weather get_meteonorm_tmy(const Transport &send, double lat, double lon, std::string key,
                          Parameters options, bool map) {
    return meteorology(send, lat, lon, "", "", key, options, map, "climate/tmy");
}

namespace {
std::string safe(std::string x) {
    for (unsigned char c : x)
        if (c < 32 || c == '"' || c == '<' || c == '>' || c == '&' || c == '\\')
            throw std::invalid_argument("Unsupported field character");
    return x;
}
std::string element(const std::string &xml, std::string name) {
    auto pos = xml.find(name + ">");
    if (pos == xml.npos)
        throw std::invalid_argument("Missing Solargis field " + name);
    pos += name.size() + 1;
    return xml.substr(pos, xml.find('<', pos) - pos);
}
} // namespace
Weather get_solargis(const Transport &send, double lat, double lon, std::string start,
                     std::string end, Strings vars, std::string key, std::string resolution,
                     std::string label, std::string zone, bool terrain, bool map) {
    static const Mapping steps{{"5", "MIN_5"},     {"10", "MIN_10"},    {"15", "MIN_15"},
                               {"30", "MIN_30"},   {"60", "HOURLY"},    {"PT05M", "MIN_5"},
                               {"PT5M", "MIN_5"},  {"PT10M", "MIN_10"}, {"PT15M", "MIN_15"},
                               {"PT30", "MIN_30"}, {"PT60M", "HOURLY"}, {"PT1H", "HOURLY"},
                               {"P1D", "DAILY"},   {"P1M", "MONTHLY"},  {"P1Y", "YEARLY"}};
    if (steps.count(resolution))
        resolution = steps.at(resolution);
    ascii::to_upper(resolution);
    ascii::to_upper(label);
    std::string fields;
    for (auto &x : vars) {
        if (!fields.empty())
            fields += ' ';
        fields += safe(x);
    }
    Request r{"https://solargis.info/ws/rest/datadelivery/request?key=" + key,
              {},
              {{"Content-Type", "application/xml"}},
              "POST"};
    r.body = "<ws:dataDeliveryRequest dateFrom=\"" + safe(start.substr(0, 10)) + "\" dateTo=\"" +
             safe(end.substr(0, 10)) +
             "\" xmlns=\"http://geomodel.eu/schema/data/request\" "
             "xmlns:ws=\"http://geomodel.eu/schema/ws/data\"><site id=\"latitude_" +
             decimal(lat) + "_longitude_" + decimal(lon) + "\" name=\"\" lat=\"" + decimal(lat) +
             "\" lng=\"" + decimal(lon) + "\"/><processing key=\"" + fields +
             "\" summarization=\"" + safe(resolution) + "\" terrainShading=\"" +
             (terrain ? "true" : "false") + "\"><timestampType>" + safe(label) +
             "</timestampType><timeZone>" + safe(zone) +
             "</timeZone></processing></ws:dataDeliveryRequest>";
    auto xml = fetch(send, r);
    Weather t;
    std::istringstream columns(element(xml, "columns")), meta(element(xml, "metadata"));
    std::string x;
    while (columns >> x)
        t.columns.push_back(x);
    while (std::getline(meta, x, '#')) {
        x = trim(x);
        auto pos = x.find(':');
        if (pos == x.npos)
            continue;
        auto k = x.substr(0, pos);
        ascii::to_lower(k);
        auto v = x.substr(pos + 1);
        if (k == "latitude" || k == "longitude" || k == "elevation") {
            constexpr std::string_view unit = " m a.s.l.";
            if (k == "elevation" && v.ends_with(unit))
                v.resize(v.size() - unit.size());
            t.meta[k == "elevation" ? "altitude" : k] = required_number(v);
        }
        else if (k == "issued" || k == "site name" || k == "summarization type" ||
                 k == "summarization period")
            t.meta[k] = v;
    }
    const Strings missing{"GHI", "GHIc", "DNI",  "DNIc", "DIF",  "GTI", "GIc",
                          "KT",  "PAR",  "PREC", "PWAT", "SDWE", "SFWE"};
    size_t pos = 0;
    while ((pos = xml.find("dateTime=\"", pos)) != xml.npos) {
        auto endpos = xml.find('>', pos);
        auto row = xml.substr(xml.rfind('<', pos), endpos - xml.rfind('<', pos));
        auto attr = [&](std::string k) {
            auto a = row.find(k + "=\"");
            if (a == row.npos)
                throw std::invalid_argument("Solargis row");
            a += k.size() + 2;
            return row.substr(a, row.find('"', a) - a);
        };
        t.utc.push_back(timestamp(attr("dateTime")));
        std::istringstream input(attr("values"));
        auto &data = t.rows.emplace_back();
        for (auto &col : t.columns) {
            double v;
            if (!(input >> v))
                throw std::invalid_argument("Solargis values");
            if (v == -9 && std::find(missing.begin(), missing.end(), col) != missing.end())
                data.emplace_back();
            else
                data.emplace_back(v);
        }
        pos = endpos;
    }
    if (map)
        apply_mapping(t, solargis::variable_map());
    return t;
}
Weather get_solaranywhere(const Transport &send, double lat, double lon, std::string key,
                          AnywhereOptions o) {
    const std::string base = "https://service.solaranywhere.com/api/v2";
    Request r{base + "/WeatherData",
              {},
              {{"X-Api-Key", key},
               {"Accept", "application/json"},
               {"content-type", "application/json; charset=utf-8"}},
              "POST"};
    Json options = {{"OutputFields", Json::array()},
                    {"SummaryOutputFields", Json::array()},
                    {"SpatialResolution_Degrees", o.resolution},
                    {"TimeResolution_Minutes", o.interval},
                    {"WeatherDataSource", safe(o.source)},
                    {"MissingDataHandling", safe(o.missing)}};
    for (const auto &k : o.fields)
        options["OutputFields"].push_back(safe(k));
    if (o.dynamics)
        options["ApplyTrueDynamics"] = true;
    if (o.probability)
        options["ProbabilityOfExceedance"] = *o.probability;
    if (o.start.empty() != o.end.empty())
        throw std::invalid_argument("Supply both dates");
    if (!o.start.empty()) {
        options["StartTime"] = safe(o.start);
        options["EndTime"] = safe(o.end);
    }
    Json site = {{"Latitude", lat}, {"Longitude", lon}};
    r.body = Json{{"Sites", Json::array({site})}, {"Options", options}}.dump();
    auto id = parse_json(fetch(send, r)).at("WeatherRequestId").get<std::string>();
    r.method = "GET";
    r.body.clear();
    r.url = base + "/WeatherDataResult/" + id;
    auto start = std::chrono::steady_clock::now();
    Json result;
    for (;;) {
        result = parse_json(fetch(send, r));
        if (result.at("Status") == "Done")
            break;
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() >=
            o.timeout)
            throw std::runtime_error("SolarAnywhere timeout");
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
    auto &item = result.at("WeatherDataResults").at(0);
    if (item.at("Status") == "Failure")
        throw std::runtime_error("SolarAnywhere request failed");
    auto &data = item.at("WeatherDataPeriods");
    auto t = table(data.at("WeatherDataPeriods"));
    for (auto &row : t.rows)
        t.utc.push_back(timestamp(std::get<std::string>(row.at(t.index("ObservationTime")))));
    if (o.map)
        rename(t, solaranywhere_map);
    auto &meta = item.at("WeatherSourceInformation");
    for (const auto &[k, value] : meta.items()) {
        auto v = json_value(value);
        if (k == "Latitude" || k == "Longitude" || k == "Elevation_Meters") {
            if (v.index() == 3)
                v = scalar(std::get<std::string>(v));
            t.meta[k == "Latitude"    ? "latitude"
                   : k == "Longitude" ? "longitude"
                                      : "altitude"] = number(v);
        } else
            t.meta[k] = v;
    }
    t.meta["time_resolution"] = json_value(data.at("TimeResolution_Minutes"));
    t.meta["spatial_resolution"] = o.resolution;
    return t;
}
} // namespace pvlib::iotools
