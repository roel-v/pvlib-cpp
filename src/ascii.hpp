#pragma once
#include <locale>
#include <string>
#include <string_view>

namespace pvlib::ascii {
// Model identifiers and protocol fields use the classic locale regardless of user settings.
inline void to_lower(std::string &s) {
    std::use_facet<std::ctype<char>>(std::locale::classic()).tolower(s.data(), s.data() + s.size());
}

inline void to_upper(std::string &s) {
    std::use_facet<std::ctype<char>>(std::locale::classic()).toupper(s.data(), s.data() + s.size());
}

inline std::string lower_copy(std::string_view input) {
    std::string result(input);
    to_lower(result);
    return result;
}
} // namespace pvlib::ascii
