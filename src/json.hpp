#pragma once
#include "records.hpp"
#include <stdexcept>
#include <string_view>
#include <utility>
namespace pvlib::iotools::records {
// Ordered object fields preserve dataframe column order.
struct Json {
    Value value;
    Strings keys;
    std::vector<Json> items;
    const Json &at(const std::string &key) const {
        for (size_t i = 0; i < keys.size(); ++i)
            if (keys[i] == key)
                return items[i];
        throw std::out_of_range(key);
    }
    Property property() const {
        Property p;
        p.value = value;
        for (size_t i = 0; i < items.size(); ++i)
            p.children[keys.empty() ? std::to_string(i) : keys[i]] = items[i].property();
        return p;
    }
};
Json parse_json(std::string_view text);
} // namespace pvlib::iotools::records
