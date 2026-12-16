#include <string_view>
// pvlib 0.16.1 pvsystem.py and iotools/panond.py (LICENSE.pvlib)
#include "records.hpp"
#include "ascii.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace pvlib::iotools {
double number(const Value &v) {
    if (auto p = std::get_if<long long>(&v))
        return double(*p);
    return std::get<double>(v);
}
namespace records {
namespace {
std::string_view trimmed(std::string_view s) {
    constexpr std::string_view whitespace = " \t\r\n";
    const auto first = s.find_first_not_of(whitespace);
    if (first == s.npos)
        return s.substr(0, 0);
    return s.substr(first, s.find_last_not_of(whitespace) - first + 1);
}
template <class T> bool parse_number(std::string_view x, T &value) {
    if (x.starts_with('+')) {
        x.remove_prefix(1);
        if (x.starts_with('-'))
            return false;
    }
    if (x.empty())
        return false;
    auto end = x.data() + x.size();
    auto result = std::from_chars(x.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}
} // namespace
double required_number(std::string_view field) {
    double value;
    if (!parse_number(trimmed(field), value))
        throw std::invalid_argument("Invalid numeric field");
    return value;
}
std::string trim(const std::string &s) { return std::string(trimmed(s)); }
bool read(std::istream &input, Strings &fields, char sep) {
    fields.clear();
    std::string line, part;
    bool quoted = false;
    while (std::getline(input, line)) {
        if (line.ends_with('\r'))
            line.pop_back();
        for (size_t i = 0; i < line.size(); ++i) {
            char ch = line[i];
            if (quoted) {
                if (ch != '"')
                    part += ch;
                else if (i + 1 < line.size() && line[i + 1] == '"') {
                    part += '"';
                    ++i;
                } else
                    quoted = false;
            } else if (ch == '"' && part.empty())
                quoted = true;
            else if (ch == sep) {
                fields.push_back(part);
                part.clear();
            } else
                part += ch;
        }
        if (!quoted) {
            fields.push_back(part);
            return true;
        }
        part += '\n';
    }
    if (quoted)
        throw std::invalid_argument("Unclosed CSV quote");
    return false;
}
Value scalar(const std::string &s, bool pan) {
    const auto x = trimmed(s);
    if (!pan && (x.empty() || x == "NaN" || x == "NA"))
        return std::monostate{};
    if (x.find('.') == x.npos) {
        long long n;
        if (parse_number(x, n))
            return n;
        if (pan)
            return s;
    }
    double d;
    if (parse_number(x, d))
        return d;
    return s;
}
} // namespace records
namespace {
Value element(const std::string &s) {
    if (s.find(',') == s.npos)
        return records::scalar(s, true);
    Numbers nums;
    Strings text;
    std::istringstream input(s);
    std::string x;
    while (std::getline(input, x, ',')) {
        text.push_back(x);
        auto v = records::scalar(x, true);
        if (!std::holds_alternative<std::string>(v))
            nums.push_back(number(v));
    }
    if (s.ends_with(','))
        text.emplace_back();
    if (nums.size() == text.size())
        return nums;
    return text;
}
} // namespace
Property read_panond(std::istream &input) {
    Strings lines;
    std::string s;
    while (std::getline(input, s)) {
        if (lines.empty() && s.starts_with("\xef\xbb\xbf"))
            s.erase(0, 3);
        if (s.ends_with('\r'))
            s.pop_back();
        lines.push_back(s);
    }
    Property root;
    std::vector<Property *> levels{&root};
    auto indent = [](const std::string &x) {
        return std::min(x.find_first_not_of(' '), x.size()) / 2;
    };
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
        const auto &line = lines[i];
        if (line.empty())
            continue;
        auto n = indent(line), eq = line.find('=');
        auto key = records::trim(line.substr(0, eq));
        if (n >= levels.size())
            throw std::invalid_argument("Indentation");
        levels.resize(n + 1);
        auto *node = &levels.back()->children[key];
        *node = {};
        if (indent(lines[i + 1]) > n) {
            levels.push_back(node);
            node = &node->children[key];
        }
        if (eq != line.npos)
            node->value =
                element(records::trim(line.substr(eq + 1, line.find('=', eq + 1) - eq - 1)));
    }
    return root;
}
} // namespace pvlib::iotools
namespace pvlib::pvsystem {
using namespace iotools;
Sam retrieve_sam(std::istream &csv) {
    Sam db;
    Strings row;
    if (!records::read(csv, row) || row.size() < 2)
        throw std::invalid_argument("Missing SAM header");
    db.fields.assign(row.begin() + 1, row.end());
    for (auto &x : db.fields)
        std::replace(x.begin(), x.end(), ' ', '_');
    for (int i = 0; i < 2; ++i)
        if (!records::read(csv, row))
            throw std::invalid_argument("Missing SAM units or keys");
    while (records::read(csv, row)) {
        if (row.size() == 1 && row[0].empty())
            continue;
        if (row.size() > db.fields.size() + 1)
            throw std::invalid_argument("Extra SAM fields");
        row.resize(db.fields.size() + 1);
        for (char &x : row.front())
            if (std::string_view(" -.()[]:+/\",").find(x) != std::string_view::npos)
                x = '_';
        db.names.push_back(row.front());
        auto &product = db.rows.emplace_back();
        for (size_t i = 1; i < row.size(); ++i) {
            if (db.fields[i - 1] != "ADRCoefficients") {
                product.push_back(records::scalar(row[i]));
                continue;
            }
            for (char &x : row[i])
                if (x == '[' || x == ']')
                    x = ' ';
            std::istringstream values(row[i]);
            Numbers coeff;
            double x;
            while (values >> x)
                coeff.push_back(x);
            if (!values.eof() || coeff.empty())
                throw std::invalid_argument("ADR coefficients");
            product.emplace_back(coeff);
        }
    }
    return db;
}
Sam retrieve_sam(std::string name, const std::filesystem::path &dir) {
    ascii::to_lower(name);
    static const std::map<std::string, std::string> files{
        {"cecmod", "sam-library-cec-modules-2019-03-05.csv"},
        {"sandiamod", "sam-library-sandia-modules-2015-6-30.csv"},
        {"adrinverter", "adr-library-cec-inverters-2019-03-05.csv"},
        {"cecinverter", "sam-library-cec-inverters-2019-03-05.csv"},
        {"sandiainverter", "sam-library-cec-inverters-2019-03-05.csv"}};
    std::ifstream input(dir / files.at(name));
    return retrieve_sam(input);
}
} // namespace pvlib::pvsystem
