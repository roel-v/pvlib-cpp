#pragma once
#include <pvlib/components.hpp>
namespace pvlib::iotools::records {
std::string trim(const std::string &s);
bool read(std::istream &input, Strings &fields, char separator = ',');
Value scalar(const std::string &s, bool pan = false);
} // namespace pvlib::iotools::records
