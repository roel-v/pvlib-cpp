#pragma once
#include <chrono>
#include <stdexcept>

namespace pvlib::calendar {
constexpr std::chrono::sys_days checked_date(int y, int m, int d) {
    // Check before constructing the compact chrono fields, which can truncate large inputs.
    if (y < 1 || y > 9999 || m < 1 || m > 12 || d < 1 || d > 31)
        throw std::invalid_argument("Calendar date");
    const auto date = std::chrono::year{y} / m / d;
    if (!date.ok())
        throw std::invalid_argument("Calendar date");
    return date;
}
} // namespace pvlib::calendar
