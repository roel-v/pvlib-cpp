#include <pvlib/modelchain.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::modelchain;
    using namespace pvlib::pvsystem;
    pvlib::location::Location site(32, -111, 700);
    auto round_trip = [&](ModelChain &chain) {
        ModelChain restored(chain.system, site, chain.models());
        restored.dc_model(chain.dc_model());
        restored.ac_model(chain.ac_model());
        restored.aoi_model(chain.aoi_model());
        restored.temperature_model(chain.temperature_model());
        restored.spectral_model(chain.spectral_model());
        restored.dc_ohmic_model(chain.dc_ohmic_model());
        restored.losses_model(chain.losses_model());
        if (restored.models() != chain.models())
            throw std::runtime_error("Model selection changed");
    };
#include "data/selection/cases.inc"
    try {
        ModelChain invalid(PVSystem{}, site);
        return 1;
    } catch (const std::invalid_argument &) {
    }
    return report(5, 25);
}
