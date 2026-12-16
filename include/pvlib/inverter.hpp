#pragma once
#include <array>
#include <vector>
#include <string_view>
namespace pvlib::inverter {
// DC voltages in V, power in W. Pnt denotes night consumption.
struct Sandia {
    double Paco, Pdco, Vdco, Pso, C0, C1, C2, C3, Pnt;
};
struct Adr {
    double Pacmax, Pnom, Vnom, Vmin, Vmax, Vdcmax, MPPTHi, MPPTLow, Pnt;
    std::array<double, 9> ADRCoefficients;
};
double sandia(double v, double p, const Sandia &);
double sandia_multi(const std::vector<double> &voltages, const std::vector<double> &powers,
                    const Sandia &);
double adr(double v, double p, const Adr &, double vtol = .1);
double pvwatts(double p, double rating, double nominal = .96, double reference = .9637);
double pvwatts_multi(const std::vector<double> &powers, double rating, double nominal = .96,
                     double reference = .9637);
struct Measurement {
    double ac, dc, voltage;
    std::string_view level;
};
Sandia fit_sandia(const std::vector<Measurement> &data, double rating, double night);
} // namespace pvlib::inverter
namespace pvlib::transformer {
// Losses expressed as fractions of nominal rating.
double simple_efficiency(double input, double no_load_loss, double load_loss, double rating);
} // namespace pvlib::transformer
