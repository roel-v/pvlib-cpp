#pragma once
#include <filesystem>
#include <istream>
#include <map>
#include <string>
#include <variant>
#include <vector>
namespace pvlib::iotools {
using Numbers = std::vector<double>;
using Strings = std::vector<std::string>;
using Value = std::variant<std::monostate, long long, double, std::string, Numbers, Strings>;
double number(const Value &v);
struct Property {
    Value value;
    std::map<std::string, Property> children;
    const Property &at(const std::string &k) const { return children.at(k); }
};
// UTF-8 input with optional BOM.
Property read_panond(std::istream &input);
} // namespace pvlib::iotools
namespace pvlib::pvsystem {
// One row per product. Preserve order and duplicate normalized names.
struct Sam {
    iotools::Strings fields, names;
    std::vector<std::vector<iotools::Value>> rows;
};
Sam retrieve_sam(std::istream &csv);
Sam retrieve_sam(std::string name, const std::filesystem::path &data_directory);
} // namespace pvlib::pvsystem
