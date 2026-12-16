#include <pvlib/modelchain.hpp>
#include <pvlib/mapping.hpp>
#include "scalar_check.hpp"
int main() {
    using namespace pvlib::pvsystem;
    using namespace pvlib::modelchain;
    Location site(32, -111, 700);
    FixedMount mount(30, 180);
    const AbstractMount &fixed = mount;
    SingleAxisTrackerMount tracker;
#include "data/stages/cases.inc"
    if (chain.infer_dc_model() != "sapm" || chain.infer_ac_model() != "adr" ||
        chain.infer_aoi_model() != "sapm" || chain.infer_temperature_model() != "sapm")
        return 1;
    try {
        chain.infer_losses_model();
        return 1;
    } catch (const std::invalid_argument &) {
    }
    chain.dc_ohmic_model("no_loss");
    chain.losses_model("no_loss");
    if (chain.dc_ohmic_model() != "no_dc_ohmic_loss" || chain.losses_model() != "no_extra_losses")
        return 1;
    chain.prepare_inputs({{1718996400., {{{"ghi", 900}, {"dni", 800}, {"dhi", 120}}}}});
    const ModelChainResult &r = chain.results.at(0);
    if (r.total_irrad.size() != 1 || !r.dc.empty())
        return 1;
    if (s.scale_voltage_current_power({{1, 1, 1, 1, 1}}).at(0).p_mp != 8)
        return 1;
    pvlib::iotools::Weather t;
    t.meta = {{"latitude", 32.},
              {"longitude", -111.},
              {"TZ", -7.},
              {"altitude", 700.},
              {"City", std::string("Test")}};
    if (Location::from_tmy(t).pytz().name() != "Etc/GMT+7")
        return 1;
    pvlib::iotools::solargis::ParameterMap p{"x", "y"};
    pvlib::iotools::solcast::ParameterMap q{"x", "y"};
    if (p.conversion(1) != 1 || q.conversion(1) != 1)
        return 1;
    return report(9, 13);
}
