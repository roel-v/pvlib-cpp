#pragma once
#include <pvlib/providers.hpp>
#include <pvlib/mapping.hpp>
#include "weather_internal.hpp"
#include "json.hpp"
#include <sstream>

namespace pvlib::iotools::service {

using namespace records;
std::string fetch(const Transport& send, const Request& request);
std::string decimal(double value);
std::int64_t timestamp(const std::string& s);
void apply_mapping(Weather& t, const std::vector<ParameterMap>& mappings);
Weather table(const Json& array);

} // namespace pvlib::iotools::service
