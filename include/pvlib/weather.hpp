#pragma once
#include <pvlib/components.hpp>
#include <cstdint>
#include <optional>
namespace pvlib::iotools {
struct Weather {
    Property nested_meta; // PVGIS metadata. Array elements use decimal index keys.
    Strings columns;
    std::vector<std::vector<Value>> rows;
    std::vector<std::int64_t> utc; // Unix seconds
    std::map<std::string, Value> meta;
    int offset_seconds = 0;
    size_t index(const std::string &column) const;
    double numeric(size_t row, const std::string &column) const;
};
Weather read_epw(std::istream &input, std::optional<int> coerce_year = {});
Weather read_tmy2(std::istream &input);
Weather read_tmy3(std::istream &input, std::optional<int> coerce_year = {},
                  bool map_variables = true);

Weather read_nsrdb_psm4(std::istream &input, bool map_variables = true);
Weather read_midc(std::istream &input, const std::map<std::string, std::string> &variable_map = {},
                  bool raw_data = false);
Weather read_srml(std::istream &input, bool map_variables = true);
// ISO-8859-1 input, UTF-8 output.
Weather read_solaranywhere(std::istream &input, bool map_variables = true);

Weather read_crn(std::istream &input, bool map_variables = true);
Weather read_solrad(std::istream &input, bool madison = false);
Weather read_surfrad(std::istream &input, bool map_variables = true);

// Input must already be decompressed. Metadata horizon contains alternating azimuth/elevation.
Weather read_bsrn(std::istream &input, const Strings &logical_records = {"0100"});
Weather read_cams(std::istream &input, bool integrated = false, std::string label = "",
                  bool map_variables = true);

Weather read_pvgis_hourly(std::istream &input, const std::string &format,
                          bool map_variables = true);
Weather read_pvgis_tmy(std::istream &input, const std::string &format, bool map_variables = true);
} // namespace pvlib::iotools
