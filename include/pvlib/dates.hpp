#pragma once
#include <cstdint>
#include <istream>
#include <vector>
#include <string>
#include <initializer_list>
#include <utility>
namespace pvlib::tools {
struct Civil {
    int year, month, day, hour = 0, minute = 0, second = 0, microsecond = 0, fold = 0;
};
class TimeZone {
    std::string key;
    std::vector<std::pair<std::int64_t, int>> changes;
    std::int64_t end;

  public:
    // The name is a label only. A name alone keeps the default zero UTC offset.
    // Use from_transitions for IANA rules exported by tools/export_zone.py.
    static TimeZone fixed_offset(std::string label, int seconds_east_of_utc) {
        return TimeZone(std::move(label), seconds_east_of_utc);
    }
    static TimeZone from_transitions(std::istream &input) { return read(input); }
    TimeZone(std::string name = "UTC", int fixed_seconds = 0);
    static TimeZone read(std::istream &transitions);
    const std::string &name() const { return key; }
    int offset(double utc) const;
    double utc(const Civil &local) const;
    Civil local(double utc) const;
};
double localize_to_utc(const Civil &local, const TimeZone &zone = {});
double datetime_to_djd(const Civil &local, const TimeZone &zone = {});
Civil djd_to_datetime(double days, const TimeZone &zone = {});
int day_of_year(Civil date);
using Index = std::vector<std::int64_t>;
// Borrows the first non-null index. Its owner must outlive all uses of the returned pointer.
const Index *get_pandas_index(std::initializer_list<const Index *> indices);
std::vector<double> normalize_max2one(std::vector<double> data);
// Pass true for a pandas Series or a single DataFrame column.
std::vector<double> normalize_max2one(std::vector<double> data, bool skip_nan);
std::vector<std::vector<double>> normalize_max2one(std::vector<std::vector<double>> data);
} // namespace pvlib::tools
