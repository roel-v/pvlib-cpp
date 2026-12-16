# pvlib-cpp verification report

See the [C++ API map](inventory/native.tsv) for pvlib-python 0.16.1 and the [README](../README.md) for usage.

## Release verification

The updated Release matrix passed **72/72** default CTests and **22,388** upstream replay comparisons per compiler on MSVC 19.52, Ubuntu GCC 13.2 and Clang 18.1.3. Each also passed the [original fixture checks](../tests/upstream/README.md#reproduce-the-follow-up) for 50 tables (265,756 rows) and 435,594 series comparisons. A separate CMake consumer used add_subdirectory, compiled all 30 public headers individually and ran on each compiler. The original portability matrix below records the earlier compiler versions.

The pinned Python 0.16.1 generator adds six AC predictions to the two Sandia fits and round-trip checks to all five selection cases. Existing expected values and numerical tolerances are unchanged. ERA5 deadline tests use an injected transport, clock and wait function. No live provider or optional SSC build was involved.

## Compiler portability

[Build commands](../README.md#build-and-run-offline) for the merged C++20 library. Each row used a fresh x86-64 Release build with CMake extensions disabled. The Linux executables ran on Ubuntu 24.04 under WSL 2 with libstdc++ and Ninja. Windows used Visual Studio 18 with private package include paths. All three builds used nlohmann/json 3.11.3.

| Platform | Compiler | Eigen | Boost.Math | CTest | Replay comparisons |
| --- | --- | --- | --- | --- | --- |
| Windows | MSVC 19.52 | 5.0.1 | 1.87 | 72/72 | 22,388 passed |
| Linux | GCC 13.3 | 3.4.0 | 1.83 | 72/72 | 22,388 passed |
| Linux | Clang 18.1.3 | 3.4.0 | 1.83 | 72/72 | 22,388 passed |

All 30 public headers compiled as independent translation units on each compiler. Each build also passed the [original fixture comparisons](../tests/upstream/README.md#reproduce-the-follow-up) for 435,594 series values and 50 weather tables containing 265,756 rows. The pinned Windows Python environment supplied the references, invoking Linux binaries via WSL for the two Linux rows. The compiler matrix covers default targets. Optional SSC, live services, other standard libraries and external engine checks are outside this run.

The Lambert W implementation now builds once inside the library, keeping Boost headers private. The view-factor calculation follows upstream squared distances before subtracting near-equal string lengths. The Sandia fit subtracts the starting current before solving for the initial slope to reduce cancellation. Reference values and test tolerances are unchanged.

## Additional Python test coverage

The [parameterized test replay](../tests/upstream/README.md) added 22,388 native checks from 1,033 upstream cases. The [original ledger](../tests/upstream/nodes.tsv) preserves those outcomes. The [follow-up ledger](../tests/upstream/remaining.tsv) accounts for all 444 remaining passing cases. It maps 134 to native adaptations, 88 to original-fixture comparisons and 147 to prior tests. Another 75 have documented exclusions. Mappings include shared and indirect checks.

Earlier verification recorded 72 passing CTests in each MSVC x64 Release and Debug build before the library cleanup. [Follow-up verification](../tests/upstream/README.md#reproduce-the-follow-up) also compares 50 weather tables and checks the original numerical series outside CTest. The review corrected unnamed MIDC columns and the co-content integral over split spline intervals. The ants2d model now also accepts one albedo per ground segment. The counts below record the earlier A-S baseline.

## Run a complete example

Build as described in the README and run `modelchain_example`. [The example](../examples/modelchain.cpp) constructs two fixed arrays with ten 320 W modules each and a shared inverter with a 5000 W DC input reference. It supplies GHI, DNI and DHI in W/m² at Unix time 1718982000 UTC for 32° N, 111° W, 700 m. With the default 20 °C air and zero wind it checks 1838.5939846358133 W AC. A parent CMake project can use `add_subdirectory` and link `pvlib::pvlib`.

## Evidence

- Windows x64, MSVC 19.52. Clean out-of-source build and final incremental recheck. All 69 CTests passed in each of Debug and Release, including negative controls. An independent Release parent project linked the library and reproduced 1838.59 W AC.
- All 63 fixture suites and eight generated source tables reproduced byte for byte, 138 files in total. See [regeneration](../tests/data/README.md#complete-verification). Tests use public upstream cases and deterministic inputs, with tolerances local to each suite. Some cases compare branch decisions, errors or structures instead of numbers.
- Upstream Python non-remote run had 1477 passes, 55 skips, 93 deselections and two expected failures. These counts describe the Python baseline. The 996 source test definitions include parameterized tests. Selected tests were translated, augmented with independent calls to the pinned Python implementation. Dependency test review included NumPy, SciPy, pandas and statsmodels. Full dependency test suites were outside this run.
- Separate checks used original source archive files, ASTM data, exported altitude and Amsterdam time zone data, solarfactors 1.6.1 and ephem 4.2.1. The optional SSC target passed its CEC test in both configurations with the library from NREL-PySAM 7.1.1.post1. Keep that pin when comparing solver results.

## Scope of the parity evidence

| Area | Supported boundary and remaining work |
| --- | --- |
| API | 403 canonical entries. 400 have same-name declarations including callbacks, typed substitutes and an upstream unimplemented method. NumPy and Numba SPA dispatch share the native batch loop. The Python compiler decorator has no runtime role. The index checks names only. |
| Numerical models | Results apply to the tested units, domains, model options and tolerances. Solvers use native failure handling. Arbitrary SciPy options, diagnostic objects, all singular curves and all combinations of model parameters remain unverified. |
| Arrays and time | Explicit vectors, maps and UTC seconds replace pandas alignment and broadcasting. Supply zone transitions over the requested period with offset margins. The zone exporter assumes at most one transition per day. Event tests cover selected dates in 1900–2100. |
| Systems | ModelChain takes typed inputs and numeric maps. Supply cell type or spectral coefficients explicitly where needed. Custom Python callables and Python warning propagation are outside the interface. Upstream loss inference remains an error. |
| Files and data | Supply decompressed streams, SAM and ASTM files, Linke and elevation grids separately. Metadata types, encodings and time zones follow the documented reader subsets. Solargis expects double-quoted dateTime and values attributes. |
| Providers | 34 entries require a caller transport, including authentication and archive handling. Tests use synthetic responses and local files. Live endpoints, provider changes and credentials remain unverified. |
| External engines | Four ephem methods require callbacks. The separate SPA C callback has mock coverage only. The native SPA implementation is tested independently. SSC fitting and solarfactors require external engines. |
