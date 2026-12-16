#include <pvlib/modelchain.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvsystem;
    using namespace pvlib::modelchain;
    Location site(32, -111, 700);
    Array a(FixedMount(30, 180));
    a.module_parameters = {{"pdc0", 320}, {"gamma_pdc", -.004}};
    a.temperature_model_parameters = {{"a", -3.47}, {"b", -.0594}, {"deltaT", 3}};
    PVSystem s({a}, {{"pdc0", 300}});
    auto preset = ModelChain::with_pvwatts(s, site);
    auto models = preset.models();
    models.clearsky = "simplified_solis";
    ModelChain chain(s, site, models);
#include "data/recovery/cases.inc"
    Array b = a;
    b.temperature_model_parameters = {{"u0", 25}, {"u1", 6.84}};
    try {
        ModelChain mixed(PVSystem({a, b}, s.inverter_parameters), site, models);
        return 1;
    } catch (const std::invalid_argument &) {
    }
    return report(3, 9);
}
