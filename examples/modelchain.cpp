// Two fixed arrays sharing one inverter. Inputs match the first pipeline fixture.
#include <pvlib/modelchain.hpp>
#include <cmath>
#include <iostream>

int main() {
    using namespace pvlib::pvsystem;
    Array east(FixedMount(30, 90)), west(FixedMount(30, 270));
    for (auto *array : {&east, &west}) {
        array->module_parameters = {{"pdc0", 320}, {"gamma_pdc", -.004}};
        array->temperature_model_parameters = {{"a", -3.47}, {"b", -.0594}, {"deltaT", 3}};
        array->modules_per_string = 10;
    }
    PVSystem system({east, west}, {{"pdc0", 5000}});
    pvlib::location::Location site(32, -111, 700);
    auto chain = pvlib::modelchain::ModelChain::with_pvwatts(system, site);
    // UTC seconds, W/m². ModelChain defaults to air at 20 °C and zero wind.
    Module weather{{"ghi", 500}, {"dni", 600}, {"dhi", 100}};
    chain.run_model({{1718982000., {weather}}});
    const auto &result = chain.results.at(0);
    std::cout << result.ac << " W AC\n";
    return std::abs(result.ac - 1838.5939846358133) < 1e-8 ? 0 : 1;
}
