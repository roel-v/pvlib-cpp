# Supported scope and verification

## Compiler portability

Release builds passed all 72 default CTest tests and 22,388 upstream replay comparisons per compiler on Windows with MSVC 19.52 and Linux with GCC 13.2 and Clang 18.1.3. See the [build instructions](guide.md) and [test coverage](../tests/upstream/README.md).

## Optional verification

The [additional checks](../tests/upstream/README.md#reproduce-the-follow-up) use original pvlib source files, ASTM data, exported altitude and Amsterdam time zone data, solarfactors 1.6.1 and ephem 4.2.1. For the optional SSC fitting test, set PVLIB_SSC_LIBRARY to the double-precision library from NREL-PySAM 7.1.1.post1.

## Scope of the parity evidence

| Area | Supported boundary and remaining work |
| --- | --- |
| API | 403 canonical entries. 400 have same-name declarations including callbacks, typed substitutes and an upstream unimplemented method. NumPy and Numba SPA dispatch share the native batch loop. The Python compiler decorator has no runtime role. A matching name alone does not establish numerical parity. |
| Numerical models | Results apply to the tested units, domains, model options and tolerances. Solvers use native failure handling. Arbitrary SciPy options, diagnostic objects, all singular curves and all combinations of model parameters remain unverified. |
| Arrays and time | Explicit vectors, maps and UTC seconds replace pandas alignment and broadcasting. Supply zone transitions over the requested period with offset margins. The zone exporter assumes at most one transition per day. Event tests cover selected dates in 1900–2100. |
| Systems | ModelChain takes typed inputs and numeric maps. Supply cell type or spectral coefficients explicitly where needed. Custom Python callables and Python warning propagation are outside the interface. Upstream loss inference remains an error. |
| Files and data | Supply decompressed streams, SAM and ASTM files, Linke and elevation grids separately. Metadata types, encodings and time zones follow the documented reader subsets. Solargis expects double-quoted dateTime and values attributes. |
| Providers | 34 entries require a caller transport, including authentication and archive handling. Tests use synthetic responses and local files. Live endpoints, provider changes and credentials remain unverified. |
| External engines | Four ephem methods require callbacks. The separate SPA C callback has mock coverage only. The native SPA implementation is tested independently. SSC fitting and solarfactors require external engines. |
