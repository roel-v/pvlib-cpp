#pragma once
#include <pvlib/arrays.hpp>
#include <pvlib/inverter.hpp>
#include <stdexcept>
#include <variant>
namespace pvlib::pvsystem {
using Values = std::vector<double>;
using ArraySeries = std::vector<Values>;
// A single time series is shared. An array list must match the system size.
using WeatherSeries = std::variant<Values, ArraySeries>;
struct PVSystem {
    std::vector<Array> arrays;
    Module inverter_parameters, losses_parameters;
    std::array<double, 9> adr_coefficients{};
    explicit PVSystem(std::vector<Array> inputs = {Array{}}, Module inverter = {},
                      Module losses = {});
    size_t num_arrays() const { return arrays.size(); }
    double pvwatts_losses() const;
    double get_ac(std::string model, const Values &power, const Values &voltage = {}) const;
    Points singlediode(const Diode &d, std::string_view method = "lambertw") const;
    double i_from_v(double voltage, const Diode &d, std::string_view method = "lambertw") const;
    std::vector<double> get_aoi(double z, double az) const;
    std::vector<double> get_iam(const Values &angle, std::string model = "physical") const;
    std::vector<iam::Regions> get_iam_diffuse(const Values &tilt, std::string model,
                                              std::string marion = "") const;
    std::vector<double> dc_ohms_from_percent() const;
    std::vector<irradiance::Poa> get_irradiance(double z, double az, const Values &dni,
                                                const Values &ghi, const Values &dhi,
                                                double extra = 1367, std::optional<double> am = {},
                                                const Values &albedo = {},
                                                std::string_view model = "haydavies") const;
    std::vector<double> get_cell_temperature(const Values &poa, const Values &air,
                                             const Values &wind, std::string_view model,
                                             const Values &eff = {}, const Values &ir = {}) const;
    ArraySeries get_cell_temperature_series(const Values &seconds, const ArraySeries &poa,
                                             const WeatherSeries &air, const WeatherSeries &wind,
                                             std::string_view model) const;
    std::vector<double> sapm_spectral_loss(double am) const;
    std::vector<double> first_solar_spectral_loss(const Values &pw, double am) const;
    std::vector<double> sapm_effective_irradiance(const Values &direct, const Values &diffuse,
                                                  double am, const Values &aoi) const;
    std::vector<double> pvwatts_dc(const Values &e, const Values &t) const;
    std::vector<Points> sapm(const Values &e, const Values &t) const;
    std::vector<Points> scale_voltage_current_power(const std::vector<Points> &data) const;
    std::vector<Diode> calcparams_cec(const Values &e, const Values &t) const;
    std::vector<Diode> calcparams_desoto(const Values &e, const Values &t) const;
    std::vector<Diode> calcparams_pvsyst(const Values &e, const Values &t) const;

  private:
    double at(const Values &, size_t) const;
    std::optional<double> optional(const Values &, size_t) const;
};
} // namespace pvlib::pvsystem
