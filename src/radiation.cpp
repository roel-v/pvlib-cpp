// Adapted from pvlib 0.16.1 iotools/{bsrn,sodapro}.py (LICENSE.pvlib)
#include "weather_internal.hpp"
#include <algorithm>
#include <sstream>
namespace pvlib::iotools {
using namespace records;
namespace {
struct Layout {
    Strings names;
    std::vector<std::pair<size_t, size_t>> bounds;
};
#include "radiation_tables.inc"
std::int64_t iso(const std::string &x) {
    return epoch(std::stoi(x.substr(0, 4)), std::stoi(x.substr(5, 2)), std::stoi(x.substr(8, 2)),
                 x.size() >= 16 ? std::stoi(x.substr(11, 2)) : 0,
                 x.size() >= 16 ? std::stoi(x.substr(14, 2)) : 0,
                 x.size() >= 19 ? std::stoi(x.substr(17, 2)) : 0);
}
} // namespace
Weather read_cams(std::istream &in, bool integrated, std::string label, bool map) {
    Weather t;
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("# Observation period", 0) == 0) {
            std::istringstream labels(line.substr(2));
            read(labels, t.columns, ';');
            break;
        }
        auto pos = line.find(": ");
        if (pos == line.npos)
            continue;
        auto key = trim(line.substr(0, pos)), v = trim(line.substr(pos + 2));
        key.erase(0, key.find_first_not_of("# "));
        if (key.rfind("Latitude", 0) == 0)
            t.meta["latitude"] = std::stod(v);
        else if (key.rfind("Longitude", 0) == 0)
            t.meta["longitude"] = std::stod(v);
        else if (key.rfind("Altitude", 0) == 0)
            t.meta["altitude"] = std::stod(v);
        else
            t.meta[key] = v;
    }
    if (t.columns.empty())
        throw std::invalid_argument("CAMS header");
    auto step = period.at(std::get<std::string>(t.meta.at("Summarization (integration) period")));
    t.meta["time_step"] = step;
    t.meta["radiation_unit"] = std::string(integrated ? "Wh/m^2" : "W/m^2");
    bool monthly = step == "1M";
    if (label.empty())
        label = monthly ? "right" : "left";
    if (label != "left" && label != "right")
        throw std::invalid_argument("Label");
    std::vector<size_t> cols;
    if (!integrated)
        for (auto &x : integrated_names)
            if (std::find(t.columns.begin(), t.columns.end(), x) != t.columns.end())
                cols.push_back(t.index(x));
    Strings row;
    while (read(in, row, ';')) {
        if (row[0].empty() || row[0][0] == '#')
            continue;
        auto sep = row[0].find('/');
        if (sep == line.npos)
            throw std::invalid_argument("CAMS interval");
        auto start = iso(row[0]), end = iso(row[0].substr(sep + 1));
        auto stamp = label == "left" ? start : end;
        if (monthly || step == "1d")
            stamp -= (stamp % 86400 + 86400) % 86400;
        if (monthly && label == "right")
            stamp -= 86400;
        t.utc.push_back(stamp);
        add(t, row);
        double hours = monthly           ? (end - start) / 3600.
                       : step == "1min"  ? 1. / 60
                       : step == "15min" ? .25
                       : step == "1h"    ? 1
                                         : 24;
        for (auto i : cols) {
            auto &x = t.rows.back()[i];
            if (!std::holds_alternative<std::monostate>(x))
                x = number(x) / hours;
        }
    }
    if (map)
        rename(t, cams_map);
    return t;
}
Weather read_bsrn(std::istream &in, const Strings &requested) {
    Weather t;
    auto &m = t.meta;
    for (auto &key : requested)
        if (!layouts.count(key))
            throw std::invalid_argument("BSRN logical record");
    auto take = [&]() {
        std::string line;
        if (!std::getline(in, line))
            throw std::invalid_argument("Incomplete BSRN header");
        return line;
    };
    take();
    auto date = take();
    std::istringstream first(date);
    long long id, version;
    int y, month;
    if (!(first >> id >> month >> y >> version))
        throw std::invalid_argument("BSRN date");
    auto base = epoch(y, month, 1);
    m["start date"] = static_cast<long long>(base);
    m["station identification number"] = id;
    m["version of data"] = version;
    while (true) {
        auto marker = take();
        if (marker.size() >= 6 && marker.substr(2, 4) == "0004")
            break;
    }
    m["date when station description changed"] = trim(take());
    auto types = take();
    m["surface type"] = std::stoll(types.substr(0, 3));
    m["topography type"] = std::stoll(types.substr(3));
    m["address"] = trim(take());
    auto phone = take(), email = take();
    m["telephone no. of station"] = trim(phone.substr(0, 20));
    m["FAX no. of station"] = trim(phone.substr(std::min<size_t>(20, phone.size())));
    m["TCP/IP no. of station"] = trim(email.substr(0, 15));
    m["e-mail address of station"] = trim(email.substr(std::min<size_t>(15, email.size())));
    auto loc = take();
    double lat = std::stod(loc.substr(0, 8)), lon = std::stod(loc.substr(8, 8));
    m["latitude_bsrn"] = lat;
    m["longitude_bsrn"] = lon;
    m["latitude"] = lat - 90;
    m["longitude"] = lon - 180;
    m["altitude"] = std::stoll(loc.substr(16, 5));
    m["identification of \"SYNOP\" station"] = trim(loc.substr(std::min<size_t>(21, loc.size())));
    m["date when horizon changed"] = trim(take());
    std::multimap<int, int> horizon;
    std::string line;
    while (std::getline(in, line) && line.find('*') == line.npos) {
        std::istringstream stream(line);
        int az, elev;
        while (stream >> az >> elev)
            if (az != -1)
                horizon.emplace(az, elev);
    }
    Numbers angles;
    for (auto [a, b] : horizon) {
        angles.push_back(a);
        angles.push_back(b);
    }
    m["horizon"] = angles;
    std::map<std::string, Strings> blocks;
    std::string key;
    do {
        if (line.size() >= 6 && line[0] == '*')
            key = line.substr(2, 4);
        else if (std::find(requested.begin(), requested.end(), key) != requested.end())
            blocks[key].push_back(line);
    } while (std::getline(in, line));
    std::map<std::int64_t, std::vector<Value>> rows;
    for (auto &[code, layout] : layouts) {
        if (blocks.empty() ? std::find(requested.begin(), requested.end(), code) == requested.end()
                           : !blocks.count(code))
            continue;
        size_t offset = t.columns.size();
        for (auto &x : layout.names)
            if (x != "day" && x != "minute" && x != "empty")
                t.columns.push_back(x);
        if (blocks.empty())
            continue;
        auto &lines = blocks.at(code);
        auto stride = layout.names.size() / layout.bounds.size();
        for (size_t i = 0; i < lines.size(); i += stride) {
            auto stamp = base + (std::stoi(lines[i].substr(0, 3)) - 1) * 86400LL +
                         std::stoi(lines[i].substr(4, 5)) * 60LL;
            auto &row = rows[stamp];
            row.resize(offset);
            for (size_t j = 2; j < layout.names.size(); ++j) {
                if (layout.names[j] == "empty")
                    continue;
                const auto &text = lines.at(i + j / layout.bounds.size());
                auto [a, b] = layout.bounds[j % layout.bounds.size()];
                auto v = a < text.size() ? scalar(text.substr(a, b - a)) : Value{};
                if (v.index() && (number(v) == -99.9 || (code != "0500" && number(v) == -999)))
                    v = std::monostate{};
                row.push_back(v);
            }
        }
    }
    if (blocks.empty())
        m.clear();
    for (auto &[stamp, row] : rows) {
        row.resize(t.columns.size());
        t.utc.push_back(stamp);
        t.rows.push_back(std::move(row));
    }
    return t;
}

Weather empty_bsrn(const Strings &codes) {
    Weather t;
    for (auto &code : codes)
        for (auto &k : layouts.at(code).names)
            if (k != "empty" && k != "day" && k != "minute")
                t.columns.push_back(k);
    return t;
}
} // namespace pvlib::iotools
