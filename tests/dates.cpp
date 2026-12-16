#include <pvlib/dates.hpp>
#include "scalar_check.hpp"
#include <vector>
#include <sstream>
#include <fstream>
#include <stdexcept>

namespace {
void check_calendar(const pvlib::tools::TimeZone &utc) {
    using namespace pvlib::tools;
    const auto before = utc.local(-0.000001);
    if (before.year != 1969 || before.month != 12 || before.day != 31 || before.hour != 23 ||
        before.minute != 59 || before.second != 59 || before.microsecond != 999999)
        throw std::runtime_error("Negative fractional timestamp");
    if (utc.utc({1, 1, 1}) != -62135596800. || utc.local(-62135596800.).year != 1 ||
        utc.utc({9999, 12, 31, 23, 59, 59}) != 253402300799. ||
        utc.local(253402300799.).year != 9999)
        throw std::runtime_error("Civil year limits");
    if (day_of_year({1900, 3, 1}) != 60 || day_of_year({2000, 3, 1}) != 61)
        throw std::runtime_error("Gregorian century rules");
    for (Civil date : {Civil{1900, 2, 29}, Civil{2000, 257, 1}, Civil{1, 1, 257},
                       Civil{0, 1, 1}, Civil{10000, 1, 1}}) {
        try {
            utc.utc(date);
        } catch (const std::invalid_argument &) {
            continue;
        }
        throw std::runtime_error("Accepted invalid calendar date");
    }
}
} // namespace

int main(int argc, char **argv) try {
    using namespace pvlib::tools;
    TimeZone utc, west("Etc/GMT+5", -18000);
    check_calendar(utc);
    std::istringstream transitions(
        "Europe/Amsterdam 1704067200 1735689600 3600\n1711846800 7200\n1729990800 3600\n");
    auto ams = TimeZone::from_transitions(transitions);
    if (TimeZone("Europe/Amsterdam").offset(1711846800) != 0 ||
        TimeZone::fixed_offset("India", 19800).offset(0) != 19800 ||
        ams.offset(1711846800) != 7200 || ams.offset(1711846799) != 3600 ||
        ams.local(1729990800).fold != 1 || ams.local(1729987200).fold != 0 ||
        ams.utc({2024, 3, 31, 2, 30}) != 1711848600)
        return 2;
    for (double t : {1704067199., 1735689600.}) {
        try {
            ams.offset(t);
            return 3;
        } catch (const std::out_of_range &) {
        }
    }
    Index a{1, 2}, b{4, 5};
    if (get_pandas_index({nullptr, &a, &b}) != &a || get_pandas_index({nullptr}))
        return 1;
    if (argc == 2) {
        std::ifstream f(argv[1]);
        ams = TimeZone::read(f);
    }

    auto compare = [](const char *key, const auto &actual, const std::vector<double> &expected) {
        if (actual.size() != expected.size())
            throw std::runtime_error("Series length");
        int offset = results[key].count;
        for (size_t i = 0; i < actual.size(); ++i)
            check(key, offset + int(i), actual[i], expected[i]);
    };

#include "data/dates/cases.inc"
    return report(10, 136);
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
