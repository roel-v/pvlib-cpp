// Adapted from pvlib-python 0.16.1 bifacial/pvfactors.py. See LICENSE.pvlib.
#include <pvlib/bifacial.hpp>
#include <sstream>
#include <iomanip>
#include <locale>
#include <stdexcept>
#include <limits>
namespace pvlib::bifacial {
std::vector<Flux> pvfactors_timeseries(const std::vector<Sample> &data, const Array &a,
                                       const Engine &engine) {
    if (a.observed < 0 || a.observed >= a.rows)
        throw std::invalid_argument("Invalid observed row");
    if (data.empty())
        return {};
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(17) << a.rows << " " << a.observed << " " << a.axis_azimuth << " "
      << a.gcr << " " << a.height << " " << a.width << " " << a.rho_front << " " << a.rho_back
      << " " << a.horizon << "\n";
    for (auto &d : data) {
        if (d.timestamp.empty() || d.timestamp.find_first_of(" \r\n\t") != std::string::npos)
            throw std::invalid_argument("Use ISO timestamps");
        s << d.timestamp << " " << d.dni << " " << d.dhi << " " << d.solar_zenith << " "
          << d.solar_azimuth << " " << d.surface_tilt << " " << d.surface_azimuth << " " << d.albedo
          << "\n";
    }
    std::istringstream input(engine(s.str()));
    input.imbue(std::locale::classic());
    std::vector<Flux> result(data.size());
    std::string token;
    for (auto &f : result)
        for (auto p : {&f.front, &f.back, &f.absorbed_front, &f.absorbed_back}) {
            if (!(input >> token))
                throw std::runtime_error("Incomplete solarfactors response");
            if (token == "nan")
                *p = std::numeric_limits<double>::quiet_NaN();
            else {
                std::istringstream v(token);
                v.imbue(std::locale::classic());
                if (!(v >> *p) || !v.eof())
                    throw std::runtime_error("Invalid solarfactors value");
            }
        }
    if (input >> token)
        throw std::runtime_error("Extra solarfactors data");
    return result;
}
} // namespace pvlib::bifacial
