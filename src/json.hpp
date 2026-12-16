#pragma once
#include "records.hpp"
#include <nlohmann/json.hpp>
#include <string_view>

namespace pvlib::iotools::records {

// Weather columns follow the provider's field order.
using Json = nlohmann::ordered_json;

Json parse_json(std::string_view text);
Value json_value(const Json& item);
Property json_property(const Json& item);

} // namespace pvlib::iotools::records
