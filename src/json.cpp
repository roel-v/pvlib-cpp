#include "json.hpp"
#include <limits>
#include <stdexcept>

namespace pvlib::iotools::records {
Json parse_json(std::string_view text) {
    auto limit_depth = [](int depth, Json::parse_event_t, Json &) {
        if (depth > 128)
            throw std::invalid_argument("JSON nesting exceeds 128 levels");
        return true;
    };
    if (text.find('\0') != text.npos)
        throw std::invalid_argument("Embedded NUL in JSON");
    try {
        return Json::parse(text, limit_depth);
    } catch (const Json::exception &e) {
        throw std::invalid_argument(e.what());
    }
}

Value json_value(const Json &item) {
    if (item.is_string())
        return item.get<std::string>();
    if (item.is_boolean())
        return item.get<bool>() ? 1LL : 0LL;
    // Weather cells store signed integers and use double for larger numbers.
    if (item.is_number_unsigned() &&
        item.get<Json::number_unsigned_t>() > std::numeric_limits<long long>::max())
        return item.get<double>();
    if (item.is_number_integer())
        return item.get<long long>();
    if (item.is_number_float())
        return item.get<double>();
    return std::monostate{};
}

Property json_property(const Json &item) {
    Property result;
    result.value = json_value(item);
    if (item.is_structured())
        for (const auto &[key, child] : item.items())
            result.children.emplace(key, json_property(child));
    return result;
}
} // namespace pvlib::iotools::records
