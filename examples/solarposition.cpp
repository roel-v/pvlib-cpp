#include <pvlib/pvlib.hpp>
#include <iostream>

int main() {
    // 2000-01-01 12:00 UTC, 45 degrees north on the prime meridian.
    const auto sun = pvlib::solarposition::get_solarposition(946728000, 45, 0);
    std::cout << "Geometric degrees: zenith " << sun.zenith
              << ", elevation " << sun.elevation << ", azimuth " << sun.azimuth << '\n';
}
