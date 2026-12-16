# pvlib-cpp

An independent C++ port of selected photovoltaic calculations from
[pvlib-python](https://github.com/pvlib/pvlib-python). This project is unaffiliated with the upstream maintainers.

The native C++20 core runs offline. The first pass across pvlib-python 0.16.1 is in verification. Python generates the reference data and supports optional external checks.

- [Port status, tested scope and remaining work](docs/port-status.md)
- [Python to C++ API map](docs/inventory/README.md)
- [Two-array AC example](examples/modelchain.cpp)

- [Parity datasets](tests/data/README.md)
- [Upstream attribution and distribution](THIRD_PARTY.md)

## ModelChain and input contracts

- Pass UTC Unix seconds. `run_model` broadcasts one weather record to all arrays or accepts one per array. POA and effective-irradiance runs need one record per array in system order.
- Use `chain.models()` for canonical configuration. Setters also accept the stage names returned by getters, including `pvwatts_dc` and `sandia_inverter`. A full run checks the current DC parameters and replaces results only on success. Holding the previous results until completion increases peak memory on repeated large runs.
- PVWatts DC supplies power alone. Use a current-producing DC model for ohmic losses and a voltage-producing one for Sandia or ADR inversion. ADR requires a single array. Invalid combinations throw `std::invalid_argument`. Valid PVWatts AC retains upstream zero output for missing irradiance and nighttime.
- Individual stages mutate results in place. Applying losses twice compounds them. `no_extra_losses()` resets the recorded factor only. Recompute DC before changing losses and recompute AC after modifying DC. A reset or moved-from mount must be replaced before use.
- Include `<pvlib/weather.hpp>` when constructing weather tables. The Location header only declares the type. Required numeric fields in the updated weather readers reject trailing junk. The Solargis elevation suffix and explicit missing markers follow their format rules.

For named parameters, use `pvlib::pvsystem::pvwatts_losses_from({.snow = 12})` for percentages
or pass `pvlib::bifacial::ants2d::IrradianceInput` to `irradiance_from`. Existing positional calls remain available.

For ERA5 requests, `get_era5_with_polling` accepts `Era5Polling`. Set `budget` in milliseconds to bound
status polling by elapsed time. The transport must honor the supplied timeout. Submission and download
use the separate request timeout in seconds. Omitting the budget keeps the legacy retry count.
The clock and wait functions can be supplied for offline testing.

## Time zones

`TimeZone("Europe/Amsterdam")` labels a fixed zero offset. For fixed zones use
`pvlib::tools::TimeZone::fixed_offset("India", 19800)` with seconds east of UTC.
The numeric Location overload takes hours. For regional rules, run
`python tools/export_zone.py Europe/Amsterdam 2024 2026 amsterdam.txt`
with the pinned reference environment and load the half-open 2024–2026 interval.

```cpp
std::ifstream input("amsterdam.txt");
auto zone = pvlib::tools::TimeZone::from_transitions(input);
```

## Build and run offline

Use CMake 3.16 or later and a C++20 compiler. The private header dependencies are
[nlohmann/json](https://json.nlohmann.me/) 3.11 or later,
[Boost.Math](https://www.boost.org/libs/math/) with standalone header support and
[Eigen](https://libeigen.gitlab.io/) 3.4 or later.
With vcpkg, install `nlohmann-json`, `boost-math` and `eigen3` and configure CMake with its toolchain file.
For a manual setup, set `nlohmann_json_DIR` and `Eigen3_DIR` to the directories containing their
CMake package configurations and `BOOST_MATH_INCLUDE_DIR` to the directory containing `boost/math`.
An embedding project can provide `nlohmann_json::nlohmann_json` and `Eigen3::Eigen` before `add_subdirectory`.
CMake downloads nothing.

From the repository root with a fresh
out-of-source BUILD_DIR environment variable, run the following in a shell configured for your build disk.

```sh
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --config Release
cd "$BUILD_DIR"
ctest -C Release --output-on-failure
```

Run `pvlib_example`, `spa_example`, `parity` and `spa_parity` from that directory (under `Release/` for Visual Studio).
Use `ctest -C Release -V` for worst absolute errors and the expected negative control failure.
In PowerShell use "$env:BUILD_DIR" in place of "$BUILD_DIR".

### Linux with GCC or Clang

On Ubuntu 24.04 the build packages are `g++`, `clang`, `cmake`, `ninja-build`,
`libboost-dev`, `libeigen3-dev` and `nlohmann-json3-dev`. With these installed
and `BUILD_DIR` set to an absolute scratch directory, run the following from the
source root. Each compiler needs its own CMake cache.

```sh
set -e
for compiler in g++ clang++; do
    out="${BUILD_DIR:?Set BUILD_DIR}/$compiler"
    cmake -S . -B "$out" -G Ninja -DCMAKE_CXX_COMPILER="$compiler" \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_EXTENSIONS=OFF
    cmake --build "$out" --parallel 4
    (cd "$out" && ctest --output-on-failure)
done
```

### Windows with MSVC

In PowerShell with Visual Studio C++ tools and the three x64 vcpkg packages
installed, set `BUILD_DIR` and `VCPKG_ROOT` to absolute paths. For Visual Studio
multi-configuration builds, select the same configuration for build and test.

```powershell
$out = Join-Path $env:BUILD_DIR 'msvc'
cmake -S . -B $out -A x64 -DCMAKE_CXX_EXTENSIONS=OFF `
    "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build $out --config Release --parallel 4
Push-Location $out
try { ctest -C Release --output-on-failure } finally { Pop-Location }
```

See the [verified compiler matrix](docs/port-status.md#compiler-portability) for versions and scope.

### Embedding

For embedding, use `add_subdirectory(path/to/pvlib-cpp)` and
`target_link_libraries(your_target PRIVATE pvlib::pvlib)`. Only the static library is
built as a subdirectory. See the [example](examples/chain.cpp) and [public header](include/pvlib/pvlib.hpp).

## Continuing port

See the [Python to C++ API map](docs/inventory/native.tsv).
The following C++20 headers extend the original scalar API.

| Header under pvlib/ | Scope |
| --- | --- |
| tools.hpp | Degree trigonometry and principal inverse angles |
| atmosphere.hpp | Pressure, air mass, water, humidity, aerosol and wind models |
| solarposition.hpp | Analytical solar geometry, UTC events, ephemeris and SPA |
| spa.hpp | Julian time, delta T, SPA intermediates, apparent and geometric outputs |

Use the same pvlib::pvlib target. The original get_solarposition stays geometric.
For refraction and equation of time use solarposition::spa_python with UTC Unix seconds
and pressure in Pa. Low-level spa::solar_position uses millibars. Specify a numerical
delta T or use spa::calculate_deltat(year, month). No time-zone database is required.
The analytical angle routines take radians where indicated. UTC event results can cross
midnight and polar dates may have no sunrise or sunset.

Use pvlib/irradiance.hpp for sky models, albedo, decomposition and inverse calculations.
Horizontal and Tilted samples must be in time order. Pass UTC day of year for solar
distance and a local date key for GTI half-day averages. An absent dew point selects
the model's missing-input bin. A supplied NaN denotes a missing observation.

Use pvlib/iam.hpp for incidence-angle modifiers, Marion integration, interpolation
and calibration. For SAPM or customized parameters pass a curve to marion_diffuse.
Conversion uses b, a_r or the ordered physical triple n, K, L. Include LICENSE.scipy
with the upstream notices. No dynamic Python or SciPy dependency is required.

Use pvlib/temperature.hpp, pvlib/pvsystem.hpp and pvlib/pvarray.hpp for temperature,
module power, PVWatts adjustments and array calibration. Fuentes takes elapsed seconds.
Prilliman takes a constant sample interval in minutes. The ADR fit implements the
default weighted soft-L1 objective with a local solver.

Use pvlib/inverter.hpp for AC and transformer power, multiple DC inputs and
Sandia estimation with measurement levels Vmin, Vnom and Vmax.

Use pvlib/clearsky.hpp for modeled fluxes and detection at constant sample intervals.
For Linke lookup run tools/export_linke.py with a fresh local output path in the pinned
environment. Open the export as a binary stream and use read_linke with latitude and
longitude. Pass its monthly result, UTC year and UTC day number to lookup_linke_turbidity.

Use pvlib/singlediode.hpp for Bishop gradients, inverse solutions and approximations.
pvlib/pvsystem.hpp exposes parameter translation, i_from_v, v_from_i, singlediode
and max_power_point. Method names follow pvlib. Solver failures can throw.

Use pvlib/ivtools.hpp for IV cleaning, ASTM metrics and model fits. To enable the
optional pvlib::cec target configure PVLIB_SSC_LIBRARY with an absolute path to the
double-precision SSC library and make its shared library available to the loader.
The core library remains independent of SSC.

Use pvlib/tracking.hpp for tracker limits, cross-axis tilt and row shading.
Angles are degrees. Use a single absolute limit or a pair of asymmetric limits.

`pvlib/bifacial.hpp` covers geometry, segmented irradiance and mismatch. For pvfactors_timeseries supply a transport callback to an external engine such as `tools/solarfactors_engine.py` (solarfactors 1.6.1).

`pvlib/spectrum.hpp` provides spectral corrections, response and QE, reference interpolation, photon energy, field mismatch and SPECTRL2. Provide an ASTM G173-03 CSV stream for reference lookup and pass the desired reference explicitly to field mismatch. `pvlib/pvarray.hpp` includes the SAPM correction.

`pvlib/losses.hpp` takes increasing timestamps in seconds. Pass manual washes on the same axis. `pvlib/scaling.hpp` takes two or more stations and explicit sampling seconds.

`pvlib/components.hpp`, `pvlib/weather.hpp` and `pvlib/mapping.hpp` accept local streams or a SAM data directory. Weather records retain column order, UTC seconds and fixed zone offset. Use nested_meta for PVGIS JSON and CSV. Supply decompressed data, a format for PVGIS and the Madison switch for SOLRAD. MIDC supports US standard-time abbreviations and UTC/GMT. Input strings use UTF-8 except SolarAnywhere ISO-8859-1.

`pvlib/dates.hpp` takes civil dates with optional fold. Run `python tools/export_zone.py Europe/Amsterdam 2000 2051 zone.txt` for an IANA zone with an exclusive end year. Read the file with `TimeZone::read` and include spare days for UTC offsets. Fixed zones need no data file.

`pvlib/modelchain.hpp` exposes typed Location and PVSystem inputs plus ModelChain and results. Pass one row of numeric maps per UTC timestamp. A shared weather map can drive all arrays. POA and effective inputs require one map per array. Use `tools/export_altitude.py` for an external elevation grid. `complete_irradiance` follows upstream estimates including potentially negative or excessive GHI or DHI.

`pvlib/providers.hpp` uses caller-supplied transport. Supply ISO UTC dates, HTTP request handling, authentication, and decompressed BSRN/ERA5 responses. Tests only use synthetic or offline data. `pvlib/astronomy.hpp` supports optional external engine callbacks.

## Upstream regression tests

[The upstream test ledger and replay](tests/upstream/README.md) track individual pytest cases. The native suites run through CTest.

`PVSystem::get_cell_temperature_series` accepts timestamps in seconds, one POA series per array and either shared `Values` or per-array `ArraySeries` for air temperature and wind. Outputs follow array order. Use `tools::normalize_max2one(column, true)` to ignore missing values when finding a pandas column maximum. The default retains NumPy NaN propagation. The standalone `snow::fully_covered_nrel` follows signed time intervals on irregular records. Cumulative sliding and rolling rainfall still require increasing timestamps.
