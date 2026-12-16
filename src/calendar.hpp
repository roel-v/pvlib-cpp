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

constexpr std::chrono::sys_seconds timestamp(int y, int m, int d, int h, int min, int sec) {
    using namespace std::chrono;
    // Widen before adding time of day. A 32-bit minute count cannot reach year 9999.
    const sys_seconds midnight = checked_date(y, m, d);
    return midnight + hours{h} + minutes{min} + seconds{sec};
}

} // namespace pvlib::calendar
