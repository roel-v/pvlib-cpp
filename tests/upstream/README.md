# pvlib-python 0.16.1 test replay

[Case ledger](nodes.tsv) · [Native runner](../upstream.cpp) · [Generated checks](cases.inc) · [Upstream source and pin](../../docs/inventory/README.md#reproduce)

Run CTest normally. The two new tests are `upstream_parity` and `upstream_wrong_reference`. Neither requires Python, services, credentials or input files at runtime. The runner reports the upstream pytest node ID and the mismatched quantity. The negative control deliberately changes the first reference.

## Scope

The 1,627 collected cases include parameter combinations. Of 1,477 passing Python cases, 1,033 have at least one assertion or calculation in this suite. There are 22,388 native comparisons including error checks. A calculation can appear in more than one case. A match does not establish parity for the entire Python test.

| replay_scope | Nodes | Meaning |
| --- | ---: | --- |
| direct | 781 | Replays a calculation called by a test, including adapted PVSystem weather calls. |
| manual | 108 | Translates specific state, selection, shape, index, error or numerical assertions in state_cases.py. |
| indirect | 144 | Replays a calculation inside a system, location or model chain. The @ prefix identifies nested calls. |
| unmapped | 199 | At least one call was serialized but has no corresponding check in this suite. |
| no serialized call | 99 | The observer saw a public call but could not encode the arguments or result. |
| no observed public call | 146 | No matching public call from the test body was recorded. Includes private helpers, setup, mocks and Python-specific checks. |
| skipped | 55 | Upstream skip conditions applied. |
| remote | 93 | Remote cases were deselected. |
| xfail | 2 | Expected failures in the pinned implementation. |

## Follow-up for the 444 cases

Join [remaining.tsv](remaining.tsv) to [nodes.tsv](nodes.tsv) by the full pytest node ID. The first ledger records the frozen observer run. Its three groups of 199, 99 and 146 passing cases with zero replay checks are the exact input to this review. Each follow-up row lists its primary evidence and the assertion or limitation it represents.

| Disposition | Cases | Interpretation |
| --- | ---: | --- |
| native | 134 | Adapted numerical, state or error checks in C++, including the optional live ephem callback. |
| fixture | 88 | Native results exercised by the original-file or original-series adapters below. |
| existing | 147 | Reused a dedicated suite for the corresponding behavior. This includes checks through public outputs for private helpers. |
| excluded | 75 | No corresponding native assertion. See the reason on each row. |

These are **case mappings**. Multiple rows can share a check. They include partial translations and do not imply that 369 new independent tests ran. In particular, comparison of public outputs cannot establish equality of every private intermediate. The native IV fit uses phi, the first derivative and the co-content shunt estimate. It does not expose theta, a second-derivative array or the other four co-content parameters. Other exclusions include pandas index alignment where a native row has one shared timestamp, Python-only warning and display contracts, dynamic keywords and SciPy result objects.

The ordinary CTest run now includes `remaining_parity`. Its 104 checks include solver limits, seeded De Soto fits, IAM failures, PVSystem dispatch, weather parsing, inverse irradiance, fractional seconds and nonuniform ground reflectance. The original 10,000-segment bifacial test uses one reflectance per ground segment in the order supplied to `ants2d::get_irradiance`. The existing scalar overload still applies a single reflectance to every segment.

### Reproduce the follow-up

Use the verified source archive and environment below. Run from the repository root. Supply the executable directory for each configuration and an unused directory outside the checkout for decompression. The ledger audit only requires the Python standard library.

```sh
python tests/reference/verify_remaining.py
python tests/reference/original_files.py <bin>/original_files <pvlib-0.16.1> <new-scratch-directory>
python tests/reference/original_series.py <bin>/original_series <pvlib-0.16.1>
python tests/reference/check_ephem.py <bin>/astronomy_parity
```

On Windows use the executable paths including `.exe`. See [optional verification](../../docs/port-status.md) for the SSC build, solarfactors and the other original files. The adapters use only public test data and offline responses. No third-party weather archive is bundled.

- The audit requires the exact 444 ordered IDs, a known disposition, a description and existing evidence paths for applicable cases. It checks bookkeeping. Run the tests separately.
- The weather comparison covers 50 tables, 265,756 rows and 1,188 numeric columns summed across reads, including repeat reads with different options. It checks column order, UTC seconds, missing values and numbers at absolute tolerance 1e-10 and relative tolerance 1e-12. Text fields and metadata are checked selectively.
- The series comparison checks lengths and 435,594 values from two Fuentes weeks, four Kimber years, four HSU series, five ASTM variants, two pathological IV fits, interior first derivatives and three 10,000-sample wavelet runs. Absolute and relative tolerances are 1e-10 except relative tolerance 1e-6 for ASTM and 1e-5 for the pathological fits and rounded derivative data. The wavelet count includes reconstruction of the input from all bands.
- Run the pinned ephem adapter to exercise the horizon shift at Golden, day 300 extraterrestrial irradiance from distance and the existing position, event and root checks.

## Method and limitations

Run from the C++ repository root with the [verification environment](../data/README.md#complete-verification). Use the extracted, hash-verified pvlib-0.16.1 archive. Choose a new directory in scratch.

```sh
python tests/reference/verify_upstream.py <path-to-pvlib-0.16.1> <new-scratch-directory>
```

The driver runs the original non-remote pytest suite with the pinned Python wheel, then compares both generated files byte for byte. Reference runs used Windows x64 CPython 3.12.1. The ledger deliberately locks outcome counts and may differ on another platform or with additional optional dependencies. Preserve the baseline until those differences are reviewed.

- `observe.py` records selected public calls from test bodies and nested calculations in pvlib.pvsystem, location and modelchain. It observes arguments at entry and values at return. It skips unrepresentable payloads and numeric arrays over 20,000 elements, and stores at most 100 records per function and case. Raw recordings belong in disposable scratch.
- `replay.py` emits C++ for supported signatures. It compares up to 17 evenly spaced elements of each broadcast scalar call, including endpoints, and complete vectors for dedicated series adapters. Indirect replay selects a supported nested calculation when direct replay is unavailable. Unsupported metadata, mock counts, display strings, and Python warnings remain outside those comparisons. `state_cases.py` supplements the trace with explicit translations.
- For finite values the default limit is 1e-10 absolute plus 1e-12 relative. The single-diode optimizer outputs i_mp, v_mp and i_xx use 1e-7 relative because neighboring maxima gave differences up to 3.4e-8 relative. SPA event times use 2e-6 seconds absolute. NaNs and the sign of infinities must match. Invalid inputs must throw the selected native exception.
- Calendar tests use UTC day of year for irradiance and the input's local day for SPA events. The fixture supplies the timestamp's UTC offset, so this check does not exercise time zone database loading. Typed weather series distinguish a shared series from per-array lists. pandas normalization uses one vector per column with skip_nan enabled.

Sources and notices are listed in [THIRD_PARTY.md](../../THIRD_PARTY.md).
