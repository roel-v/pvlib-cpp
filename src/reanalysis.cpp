// pvlib-python 0.16.1 iotools (LICENSE.pvlib)
#include "provider_internal.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <thread>
namespace pvlib::iotools {
using namespace service;

Weather get_era5(const Transport &send, double lat, double lon, std::string start, std::string end,
                 Strings variables, std::string key, bool map, double timeout) {
    Era5Polling polling;
    polling.request_timeout = timeout;
    return get_era5_with_polling(send, lat, lon, std::move(start), std::move(end),
                                 std::move(variables), std::move(key), polling, map);
}

Weather get_era5_with_polling(const Transport &send, double lat, double lon, std::string start,
                              std::string end, Strings variables, std::string key,
                              const Era5Polling &polling, bool map) {
    using namespace std::chrono;
    const double timeout = polling.request_timeout;
    if (!std::isfinite(timeout) || timeout <= 0 || !polling.now ||
        (polling.budget && polling.budget->count() <= 0))
        throw std::invalid_argument("ERA5 polling parameters");
    const Mapping shortnames{{"d2m", "temp_dew"},      {"t2m", "temp_air"}, {"sp", "pressure"},
                             {"ssrd", "ghi"},          {"fdir", "bhi"},     {"tp", "precipitation"},
                             {"strd", "longwave_down"}};
    const Mapping longnames{{"2m_dewpoint_temperature", "temp_dew"},
                            {"2m_temperature", "temp_air"},
                            {"surface_pressure", "pressure"},
                            {"surface_solar_radiation_downwards", "ghi"},
                            {"total_sky_direct_solar_radiation_at_surface", "bhi"},
                            {"total_precipitation", "precipitation"},
                            {"surface_thermal_radiation_downwards", "longwave_down"}};
    for (auto &name : variables) {
        for (auto &[a, b] : longnames)
            if (b == name) {
                name = a;
                break;
            }
        if (name.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789") != name.npos)
            throw std::invalid_argument("ERA variable");
    }
    for (auto &d : {start, end})
        if (d.size() < 10 || d.substr(0, 10).find_first_not_of("0123456789-") != d.npos)
            throw std::invalid_argument("ERA date");
    const std::string base = "https://cds.climate.copernicus.eu/api/retrieve/v1/";
    Request r{base + "processes/reanalysis-era5-single-levels-timeseries/execution",
              {},
              {{"PRIVATE-TOKEN", key}, {"Content-Type", "application/json"}},
              "POST"};
    r.timeout = timeout;
    Json inputs = {{"variable", variables},
                   {"location", {{"longitude", lon}, {"latitude", lat}}},
                   {"date", Json::array({start.substr(0, 10) + "/" + end.substr(0, 10)})},
                   {"data_format", "csv"}};
    r.body = Json{{"inputs", inputs}}.dump();
    auto submission = parse_json(fetch(send, r));
    auto id = submission.at("jobID").get<std::string>();
    r.method = "GET";
    r.url = base + "jobs/" + id;
    r.body.clear();
    const auto started = polling.now();
    auto remaining = [&] {
        auto left = *polling.budget - floor<milliseconds>(polling.now() - started);
        if (left <= milliseconds::zero())
            throw std::runtime_error("ERA5 polling timed out");
        return left;
    };
    for (size_t i = 1;; ++i) {
        if (polling.budget)
            r.timeout = std::min(timeout, duration<double>(remaining()).count());
        auto state = parse_json(fetch(send, r)).at("status").get<std::string>();
        milliseconds delay{1000};
        if (polling.budget)
            delay = std::min(delay, remaining());
        if (state == "successful")
            break;
        if (state == "failed" || (!polling.budget && i > timeout))
            throw std::runtime_error("ERA5 failed or timed out");
        if (polling.wait)
            polling.wait(delay);
        else
            std::this_thread::sleep_for(delay);
    }
    r.timeout = timeout;
    r.url += "/results";
    auto href = parse_json(fetch(send, r)).at("asset").at("value").at("href").get<std::string>();
    std::istringstream csv(fetch(send, {href, {}, {}, "GET", "", timeout}));
    Weather t;
    t.nested_meta = json_property(submission.at("metadata"));
    t.meta["jobID"] = id;
    Strings cols, row;
    if (!read(csv, cols))
        throw std::invalid_argument("ERA header");
    for (auto &k : cols)
        if (k != "latitude" && k != "longitude" && k != "valid_time")
            t.columns.push_back(k);
    while (read(csv, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        auto &out = t.rows.emplace_back();
        for (size_t i = 0; i < cols.size(); ++i) {
            auto &x = row.at(i);
            auto &k = cols[i];
            if (k == "latitude" || k == "longitude") {
                t.meta.emplace(k, scalar(x));
                continue;
            }
            if (k == "valid_time") {
                t.utc.push_back(timestamp(x));
                continue;
            }
            auto v = scalar(x);
            if (map && v.index()) {
                double d = number(v);
                if (k == "d2m" || k == "t2m" || k == "sst" || k == "skt")
                    v = d - 273.15;
                else if (k == "ssrd" || k == "fdir" || k == "strd")
                    v = d / 3600;
                else if (k == "tp")
                    v = d * 100;
            }
            out.push_back(v);
        }
    }
    if (map) {
        rename(t, shortnames);
        rename(t, longnames);
    }
    return t;
}
Weather get_merra2(const Transport &send, double lat, double lon, std::string start,
                   std::string end, std::string token, Strings datasets, Strings variables,
                   bool map) {
    if (variables.empty() || (datasets.size() != 1 && variables.size() != datasets.size()))
        throw std::invalid_argument("Dataset count");
    Weather t;
    t.columns = variables;
    t.meta["dataset"] = datasets.size() == 1 ? Value(datasets.front()) : Value(datasets);
    auto coord = [](double x) { return decimal(std::nearbyint(x * 10000) / 10000); };
    Request r{
        "https://api.giovanni.earthdata.nasa.gov/timeseries",
        {{"location", "[" + coord(lat) + "," + coord(lon) + "]"}, {"time", start + "/" + end}},
        {{"Authorization", "Bearer " + token}}};
    std::map<std::int64_t, std::vector<Value>> samples;
    for (size_t i = 0; i < variables.size(); ++i) {
        auto dataset = datasets[datasets.size() == 1 ? 0 : i];
        auto &name = variables[i];
        std::replace(dataset.begin(), dataset.end(), '.', '_');
        r.params["data"] = dataset + "_" + name;
        std::istringstream in(fetch(send, r));
        auto &meta = t.nested_meta.children[name].children;
        std::string line;
        while (std::getline(in, line) && !trim(line).empty()) {
            auto pos = line.find(',');
            if (pos == line.npos)
                throw std::invalid_argument("MERRA metadata");
            meta[line.substr(0, pos)].value = trim(line.substr(pos + 1));
        }
        auto field = [&](auto k) { return required_number(std::get<std::string>(meta.at(k).value)); };
        t.meta["latitude"] = field("lat");
        t.meta["longitude"] = field("lon");
        double fill = field("undef");
        Strings row;
        read(in, row);
        auto col = std::find(row.begin(), row.end(), "Data") - row.begin();
        while (read(in, row)) {
            if (row[0].empty())
                continue;
            auto &values = samples[timestamp(row[0])];
            values.resize(variables.size());
            double x = required_number(row.at(col));
            if (x != fill)
                values[i] = map && name == "T2M" ? x - 273.15 : x;
        }
    }
    for (auto &[time, values] : samples) {
        t.utc.push_back(time);
        t.rows.push_back(std::move(values));
    }
    if (map)
        rename(t, {{"SWGDN", "ghi"},
                   {"SWGDNCLR", "ghi_clear"},
                   {"ALBEDO", "albedo"},
                   {"LWGNT", "longwave_net"},
                   {"LWGAB", "longwave_down"},
                   {"T2M", "temp_air"},
                   {"PS", "pressure"},
                   {"TOTEXTTAU", "aod550"},
                   {"TQV", "precipitable_water"}});
    return t;
}
} // namespace pvlib::iotools
