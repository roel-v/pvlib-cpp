#pragma once
#include <pvlib/iam.hpp>
#include <pvlib/tracking.hpp>
#include <pvlib/pvsystem.hpp>
#include <pvlib/temperature.hpp>
#include <pvlib/irradiance.hpp>
#include <memory>
namespace pvlib::pvsystem {
struct AbstractMount {
    std::string racking_model;
    std::optional<double> module_height;
    virtual tracking::Orientation get_orientation(double zenith, double azimuth) const = 0;
    virtual ~AbstractMount() = default;
};
struct FixedMount : AbstractMount {
    double surface_tilt, surface_azimuth;
    FixedMount(double tilt = 0, double facing = 180)
        : surface_tilt(tilt), surface_azimuth(facing) {}
    tracking::Orientation get_orientation(double, double) const override {
        return {surface_tilt, surface_azimuth};
    }
};
struct SingleAxisTrackerMount : AbstractMount {
    double axis_tilt, axis_azimuth;
    std::array<double, 2> limits{-90, 90};
    bool backtrack = true;
    double gcr = 2. / 7, cross_axis_tilt = 0;
    SingleAxisTrackerMount(double tilt = 0, double facing = 0)
        : axis_tilt(tilt), axis_azimuth(facing) {}
    tracking::Orientation get_orientation(double zenith, double azimuth) const override;
};
struct Array {
    std::shared_ptr<const AbstractMount> mount;
    double albedo = .25;
    std::string name, module_type, cell_type;
    Module module_parameters, temperature_model_parameters, array_losses_parameters;
    int modules_per_string = 1, strings = 1;
    std::vector<double> theta_ref, iam_ref, spectral_coefficients;
    std::string interp_method = "linear";
    bool normalize = true;
    Array(FixedMount m = {}) : Array(std::make_shared<FixedMount>(m)) {}
    Array(SingleAxisTrackerMount m) : Array(std::make_shared<SingleAxisTrackerMount>(m)) {}
    explicit Array(std::shared_ptr<const AbstractMount> m, std::string module_type = "",
                   std::string surface_type = "");
    double get_aoi(double zenith, double azimuth) const;
    irradiance::Poa get_irradiance(double zenith, double azimuth, double dni, double ghi,
                                   double dhi, double extra = 1367,
                                   std::optional<double> airmass = {},
                                   std::optional<double> ground = {},
                                   std::string_view model = "haydavies",
                                   std::string_view perez = "allsitescomposite1990") const;
    double get_iam(double aoi, std::string model = "physical") const;
    iam::Regions get_iam_diffuse(double tilt, std::string model, std::string marion = "") const;
    double get_cell_temperature(double poa, double air, double wind, std::string_view model,
                                std::optional<double> effective = {},
                                std::optional<double> longwave = {}) const;
    std::vector<double> get_cell_temperature(const std::vector<temperature::Weather> &samples,
                                             std::string_view model) const;
    double dc_ohms_from_percent() const;
};
} // namespace pvlib::pvsystem
