#include <pvlib/components.hpp>
#include "scalar_check.hpp"
#include <fstream>
#include <sstream>
int main(int argc, char **argv) {
    using namespace pvlib::pvsystem;
    using namespace pvlib::iotools;
    auto require = [](bool x) {
        if (!x)
            throw std::runtime_error("Component mismatch");
    };
    std::istringstream spaced_pan("\xef\xbb\xbf" "Power = \t42 \r\nName = \tTest Module \r\nEnd\n");
    const auto fields = read_panond(spaced_pan);
    require(number(fields.at("Power").value) == 42);
    require(std::get<std::string>(fields.at("Name").value) == "Test Module");
    std::filesystem::path root = argc == 2 ? argv[1] : "";
#include "data/components/cases.inc"
    if (argc == 2) {
        std::ifstream module(root / "tests/data/ET-M772BH550GL.PAN");
        std::ifstream inverter(root / "tests/data/CPS SCH275KTL-DO-US-800-250kW_275kVA_1.OND");
        auto spec = read_panond(module).at("PVObject_");
        auto inv = read_panond(inverter).at("PVObject_");
        require(number(spec.at("Voc").value) == 49.9);
        require(number(spec.at("BifacialityFactor").value) == .7);
        require(std::get<Numbers>(spec.at("PVObject_IAM").at("IAMProfile").at("Point_5").value) ==
                Numbers{50, .98});
        require(number(inv.at("NbMPPT").value) == 12);
        require(number(inv.at("TanPhiMin").value) == -.75);
        require(std::get<Numbers>(inv.at("Converter").at("ProfilPIOV2").at("Point_5").value) ==
                Numbers{75795.9, 75000.});
    }
    return report(3, 3);
}
