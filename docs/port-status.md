# pvlib-cpp verification report

See the [C++ API map](inventory/native.tsv) for pvlib-python 0.16.1 and the [README](../README.md) for usage.

## Additional Python test coverage

The [parameterized test replay](../tests/upstream/README.md) added 22,388 native checks from 1,033 upstream cases. The [original ledger](../tests/upstream/nodes.tsv) preserves those outcomes. The [follow-up ledger](../tests/upstream/remaining.tsv) accounts for all 444 remaining passing cases. It maps 134 to native adaptations, 88 to original-fixture comparisons and 147 to prior tests. Another 75 have documented exclusions. Mappings include shared and indirect checks.

The current total is 72 passing CTests in each clean MSVC x64 Release and Debug build. [Follow-up verification](../tests/upstream/README.md#reproduce-the-follow-up) also compares 50 weather tables and checks the original numerical series outside CTest. The review corrected unnamed MIDC columns and the co-content integral over split spline intervals. The ants2d model now also accepts one albedo per ground segment. The counts below record the earlier A–S baseline.

## Run a complete example

Build as described in the README and run `modelchain_example`. [The example](../examples/modelchain.cpp) constructs two fixed arrays with ten 320 W modules each and a shared inverter with a 5000 W DC input reference. It supplies GHI, DNI and DHI in W/mÂ² at Unix time 1718982000 UTC for 32Â° N, 111Â° W, 700 m. With the default 20 Â°C air and zero wind it checks 1838.5939846358133 W AC. A parent CMake project can use `add_subdirectory` and link `pvlib::pvlib`.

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
| Arrays and time | Explicit vectors, maps and UTC seconds replace pandas alignment and broadcasting. Supply zone transitions over the requested period with offset margins. The zone exporter assumes at most one transition per day. Event tests cover selected dates in 1900â€“2100. |
| Systems | ModelChain takes typed inputs and numeric maps. Supply cell type or spectral coefficients explicitly where needed. Custom Python callables and Python warning propagation are outside the interface. Upstream loss inference remains an error. |
| Files and data | Supply decompressed streams, SAM and ASTM files, Linke and elevation grids separately. Metadata types, encodings and time zones follow the documented reader subsets. Solargis expects double-quoted dateTime and values attributes. |
| Providers | 34 entries require a caller transport, including authentication and archive handling. Tests use synthetic responses and local files. Live endpoints, provider changes and credentials remain unverified. |
| External engines | Four ephem methods require callbacks. The separate SPA C callback has mock coverage only. The native SPA implementation is tested independently. SSC fitting and solarfactors require external engines. |
