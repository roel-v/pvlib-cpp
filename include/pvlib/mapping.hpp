#pragma once
#include <cmath>
#include <functional>
#include <string>
#include <vector>
// pvlib-python 0.16.1 iotools/{solcast,solargis}.py (LICENSE.pvlib)
namespace pvlib::iotools {
struct ParameterMap {
    std::string source, pvlib_name;
    std::function<double(double)> conversion = [](double x) { return x; };
};
namespace solcast {
using ParameterMap = pvlib::iotools::ParameterMap;
inline const std::vector<ParameterMap> &variable_map() {
    static const std::vector<ParameterMap> data{
        {"air_temp", "temp_air"},
        {"surface_pressure", "pressure", [](double x) { return x * 100; }},
        {"dewpoint_temp", "temp_dew"},
        {"gti", "poa_global"},
        {"wind_speed_10m", "wind_speed"},
        {"wind_direction_10m", "wind_direction"},
        {"azimuth", "solar_azimuth", [](double x) { return -x - 360 * std::floor(-x / 360); }},
        {"precipitable_water", "precipitable_water", [](double x) { return x / 10; }},
        {"zenith", "solar_zenith"},
        {"clearsky_dhi", "dhi_clear"},
        {"clearsky_dni", "dni_clear"},
        {"clearsky_ghi", "ghi_clear"},
        {"clearsky_gti", "poa_global_clear"}};
    return data;
}
} // namespace solcast
namespace solargis {
using ParameterMap = pvlib::iotools::ParameterMap;
inline const std::vector<ParameterMap> &variable_map() {
    static const std::vector<ParameterMap> data{
        {"GHI", "ghi"},
        {"GHI_C", "ghi_clear"},
        {"GHIc", "ghi_clear"},
        {"DNI", "dni"},
        {"DNI_C", "dni_clear"},
        {"DNIc", "dni_clear"},
        {"DIF", "dhi"},
        {"GTI", "poa_global"},
        {"GTI_C", "poa_global_clear"},
        {"GTIc", "poa_global_clear"},
        {"SE", "solar_elevation"},
        {"SA", "solar_azimuth", [](double x) { return x + 180; }},
        {"TEMP", "temp_air"},
        {"TD", "temp_dew"},
        {"AP", "pressure", [](double x) { return x * 100; }},
        {"RH", "relative_humidity"},
        {"WS", "wind_speed"},
        {"WD", "wind_direction"},
        {"INC", "aoi"},
        {"PWAT", "precipitable_water", [](double x) { return x / 10; }}};
    return data;
}
} // namespace solargis
} // namespace pvlib::iotools
