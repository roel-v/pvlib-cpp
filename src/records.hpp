#pragma once
#include <pvlib/components.hpp>
#include <string_view>

namespace pvlib::iotools::records {

std::string trim(const std::string& s);
bool read(std::istream& input, Strings& fields, char separator = ',');
double required_number(std::string_view field);
Value scalar(const std::string& s, bool pan = false);

} // namespace pvlib::iotools::records
