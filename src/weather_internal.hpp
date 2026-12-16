#pragma once
#include <pvlib/weather.hpp>
#include "records.hpp"

namespace pvlib::iotools::records {

using Mapping = std::map<std::string, std::string>;
std::int64_t epoch(int year, int month, int day, int hour = 0, int minute = 0, int second = 0);
int digits(std::string_view text, size_t start, size_t width);
std::int64_t iso_timestamp(std::string_view text);
void rename(Weather& tab, const Mapping& mapping);
void add(Weather& tab, const Strings& row);
void skip(std::istream& input, int lines);

} // namespace pvlib::iotools::records
