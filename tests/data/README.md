# Parity dataset policy

For the entire port see [complete verification](#complete-verification).

Each port owns its test vectors, generator and reference version. Native tests must run offline
against checked-in data without Python or a sibling repository. Only the regeneration and upgrade
comparison tools require the upstream implementation.

1. Pin the upstream version and generation dependencies. Generate expected values with the actual
   upstream library, never the C++ code. Record source tag, callable, options, units, row identifiers,
   stable order and precision. Supply a manifest with row counts and checksums and a regeneration command.
2. Keep a compact, reviewable set of public synthetic fixtures per function and for an end-to-end
   chain. Use a deterministic larger grid for extended checks. Keep personal installations, measured
   household data and third-party archives out of the public fixtures.
3. Include zero, normal and high input, both sides of branches, exact breakpoints, leap day,
   negative incidence, azimuth wrap, low sun, night, and boundary values of documented parameters.
   For Erbs include kt=0.22 and 0.8, cos(zenith)=0.065, 87 degrees and neighbours, day 1 and 366,
   and paired default versus overridden low-sun settings. Test explicit units and the date argument.
4. For temperature and DC include wind sensitivity, zero irradiance, 1000 W/m² at 25 °C,
   negative temperature coefficient, cold and hot cells, distinct rated powers and changed reference
   temperatures. Verify upstream default calls as well as fully specified arguments.
5. Define per-output absolute and relative tolerances before review. Verify finite outputs, row coverage
   and input alignment. Represent unsupported inputs and expected exceptional values explicitly.
   Test that a deliberately wrong reference value fails. Report the worst row per quantity.
6. Regenerate to a separate destination on candidate upstream versions. Review changed rows and
   changed semantics before adopting a baseline. Never overwrite the accepted fixtures during tests.

## Reproduce the 0.16.1 baseline

From the repository root, use CPython 3.12 (baseline 3.12.1, Windows x64) and uv.
Set JOB to an empty build job directory with TEMP, TMP and UV_CACHE_DIR on the build disk.
In PowerShell with JOB in the environment, run

```powershell
uv venv --python 3.12 "$env:JOB/ref"
uv pip sync --python "$env:JOB/ref" tests/reference/requirements.txt
& "$env:JOB/ref/Scripts/python.exe" tests/reference/generate.py "$env:JOB/candidate"
foreach ($f in Get-ChildItem tests/data/vectors) {
    if ((Get-FileHash $f.FullName).Hash -ne (Get-FileHash "$env:JOB/candidate/$($f.Name)").Hash) {
        throw "Changed $($f.Name)"
    }
}
```

On POSIX use ref/bin/python. The destination must be new. For upgrades change the guard,
manifest version and lock together in a candidate copy. Inspect differences before replacing
any baseline. Different math libraries may affect final digits.

[vectors/manifest.txt](vectors/manifest.txt) records SHA-256 over ASCII LF files.
Rows use 17 significant digits and zero-based IDs in generator order. The native harness
compiles these data directly. Scalar rows contain callable, ID, exact call and expected
scalar or aggregate in [header](../../include/pvlib/pvlib.hpp) field order. Missing trailing
arguments exercise defaults. Total irradiance's eighth native argument maps to Python
keyword albedo. Erbs 0–5 bracket kt 0.22 and 0.8, 6–11 bracket acos(0.065) and 87 degrees,
16–17 pair default and custom low-sun options. Day 60 represents February 29 in a leap year.

Chain and grid rows give ID, day, zenith, solar azimuth, tilt, surface azimuth (degrees),
GHI (W/m²), air (°C), effective fraction, expected global POA (W/m²), cell (°C), DC (W).
Use default erbs, get_total_irradiance and pvsyst_cell, then pvwatts_dc with effective
fraction times POA, 400 W rating and gamma −0.004/°C. Grid order follows the Cartesian
product in [generate.py](../reference/generate.py), GHI varying fastest.

Require finite values and absolute error ≤ A + 1e-12 × |reference|. A is 1e-12 for
clearness_index, kt and projection, 1e-9 in stated units for all other outputs.
NaN, infinities, zero denominators and out-of-contract inputs have no expected result.
The negative control substitutes 401 W for a 400 W reference.

## Geometric SPA

Use the same pinned environment and fresh destinations. Run from the repository root.

```powershell
$python = "$env:JOB/ref/Scripts/python.exe"
& $python tests/reference/generate_spa.py "$env:JOB/spa"
& $python tests/reference/spa_tables.py "$env:JOB/spa_tables.inc"
foreach ($f in Get-ChildItem tests/data/spa) {
    if ((Get-FileHash $f.FullName).Hash -ne (Get-FileHash "$env:JOB/spa/$($f.Name)").Hash) {
        throw "Changed $($f.Name)"
    }
}
if ((Get-FileHash src/spa_tables.inc).Hash -ne (Get-FileHash "$env:JOB/spa_tables.inc").Hash) {
    throw "Changed SPA tables"
}
```

[SPA manifest](spa/manifest.txt) covers ASCII LF native aggregates. Each row has a zero-based
ID, optional argument count (0 for defaults, 1 for altitude, 2 for altitude and ΔT),
UTC Unix seconds as round-trip floating literals, degrees north, degrees east, altitude
in metres, ΔT in seconds, then geometric zenith, elevation and azimuth in degrees
(17 significant digits). The oracle calls pvlib.solarposition.get_solarposition with the
default nrel_numpy method and checks input index alignment. No C++ output enters the generator.

Cases 0–2 span the epoch, 3 approaches zenith, 4–5 straddle north, 6–10 vary defaults,
altitude and ΔT, 11–12 cross leap-day midnight, 13–14 cross the horizon and 15–18
cover both poles. The grid iterates latitude, longitude, altitude/ΔT pair, date and hour
in [generator order](../reference/generate_spa.py).

Require finite in-range angles. Absolute limits are 1e-7° for zenith, elevation and spherical
separation (twice the arcsine of half the unit-vector chord). Also require wrapped azimuth
error ≤ 1e-6° when the reference horizontal projection exceeds 0.1. Relative tolerances
are zero. The negative control rotates case 3 by 90° in azimuth to test the vector check.
Exact zenith and nadir have no unique azimuth. Nonfinite inputs are outside the contract.

## UTC to DC

Use the pinned environment above. Regenerate to a new directory and compare with the
[manifest and vectors](utc_dc/manifest.txt) using PowerShell.

```powershell
& "$env:JOB/ref/Scripts/python.exe" tests/reference/generate_utc_dc.py "$env:JOB/utc_dc"
if ($LASTEXITCODE) { throw "Generation failed" }
foreach ($f in Get-ChildItem tests/data/utc_dc) {
    if ((Get-FileHash $f.FullName).Hash -ne (Get-FileHash "$env:JOB/utc_dc/$($f.Name)").Hash) {
        throw "Changed $($f.Name)"
    }
}
```

The [generator](../reference/generate_utc_dc.py) calls pvlib-python 0.16.1
get_solarposition, erbs with a UTC Timestamp, get_total_irradiance, pvsyst_cell
and pvwatts_dc. Synthetic inputs include weather and an effective irradiance factor.
No weather is inferred from coordinates. Each row has a zero-based ID, custom flag,
UTC Unix seconds, degrees north and east, tilt and facing in degrees, GHI (W/m²),
air (°C), wind (m/s), effective fraction, expected UTC day of year and expected results.
Timestamps use round-trip literals. Other numbers use 17 significant digits, ASCII LF.

Results in order are geometric zenith and azimuth (degrees), kt, DNI, DHI, POA direct,
sky, ground, diffuse and global, cell temperature (°C), effective irradiance and DC (W).
All irradiances use W/m². Cell heating uses incident global POA. Effective irradiance
is global POA times the supplied fraction.

| Option | Default path | Custom path |
| --- | ---: | ---: |
| Altitude (m), ΔT (s) | 0, 67 | 1500, 69.2 |
| Albedo | 0.25 | 0.6 |
| PVsyst u_c, u_v, efficiency, absorption | 29, 0, 0.1, 0.9 | 22, 6, 0.2, 0.95 |
| Rating (W), gamma (/°C), reference (°C) | 400, −0.004, 25 | 520, −0.003, 20 |

Cases 0–4 cover defaults, wind cooling, rear incidence and night. Cases 5–6 cross
the 87° Erbs cutoff. Cases 7–10 cross leap-day and year boundaries. Case 11 is near
zenith. The grid varies site, seasonal date, three-hour UTC slot and custom flag, in
that order. Some nonzero GHI below the horizon deliberately tests the diffuse fallback.

The native test derives the UTC day from post-epoch seconds and carries native results
through every stage. Require exact day agreement and finite absolute errors ≤ 1e-10
for kt and ≤ 1e-7 for zenith, spherical direction and physical outputs in their units.
Relative tolerances are zero. The negative control raises case 0's expected DC by 1 W.
Run `ctest -V -R utc_dc` from the build directory (add `-C Release` for Visual Studio).

## Scalar extension suites

From the same pinned environment, run the following in PowerShell with a fresh job directory.

```powershell
foreach ($name in 'degree','atmosphere','analytical','spa_math','events','sky','split','perez','inverse','extra','iam','optics','calibration','thermal','modules','transient','adr','view','sheds','geometry','modifiers','photons','bands','losses','scaling','components','mapping','dates','sites','arrays','systems','selection','pipeline','recovery','requests_data','endpoints','archive','acis','commercial','reanalysis') {
    & "$env:JOB/ref/Scripts/python.exe" "tests/reference/$name.py" "$env:JOB/$name"
    if ($LASTEXITCODE) { throw "Failed $name" }
    foreach ($f in Get-ChildItem "tests/data/$name") {
        if ((Get-FileHash $f.FullName).Hash -ne (Get-FileHash "$env:JOB/$name/$($f.Name)").Hash) {
            throw "Changed $name/$($f.Name)"
        }
    }
}
```

Each directory contains ASCII LF cases.inc and a SHA-256 manifest. Rows identify the
quantity, sequential index within quantity, actual call and reference in round-trip decimal.
Use the units in the corresponding public headers. A missing literal represents NaN,
infinity retains its sign and std::nullopt omits an argument. Exact exceptional masks
are required. The shared harness uses absolute 1e-10 plus 1e-12 relative except UTC event
offsets which allow 2 microseconds absolute. Run CTest verbosely for worst rows.

| Suite | Rows | Source and conventions |
| --- | ---: | --- |
| degree | 180 | tools.py, signed axes, 15° grid, inverse domains. Quarter-turn tangent depends on libm. |
| atmosphere | 150 | test_atmosphere.py scalar cases and grids. Negative heights follow NumPy real arithmetic. |
| analytical | 570 | test_solarposition.py PR 431 and annual samples. Angles in radians, time in minutes. |
| spa_math | 377 | test_spa.py example, Julian dates, delta T breakpoints, six wrapper outputs. |
| events | 630 | UTC events relative to midnight in seconds, Ephemeris angles in degrees, solar hours, distance in AU. |

Day boundaries are UTC. Events compare missing rise/set as NaN. The named-zone tests
in Python have no C++ equivalent in these suites. Optional Python engines and pandas
container behaviour are separate from numerical agreement. No test validates all possible inputs.

### Irradiance

Sky (295) covers water, ground, component limits and diffuse models. Split (331)
checks horizontal decomposition and reconstruction. Perez (432) checks coefficients,
spline and component dispatch. Inverse (306 comparisons in 372 lines) uses UTC day of
year for radiation and local YYYYMMDD for GTI grouping, including a midnight crossing.
Extra (42) covers ASCE, Spencer and NREL day numbers. Fluxes are W/m².
Regenerate src/perez_tables.inc and src/dirint_tables.inc with tests/reference/perez_tables.py
and dirint_tables.py respectively, each taking one fresh file path. Compare SHA-256.
For upstream tests add pytest==8.4.2 and pytest-mock==3.15.1 to the isolated generator
environment. Run pytest -p no:cacheprovider tests/test_irradiance.py tests/test_albedo.py
from the verified sdist. Optional backends can be skipped.

### Incidence-angle modifiers

iam (412), optics (210) and calibration (34) adapt test_iam.py. The inputs include
negative angles, missing values, boundary knots, viewing regions and custom weights.
Only convert.n and convert.L use 1e-6 relative plus 1e-10 absolute because Powell
paths vary with floating-point reductions. Upstream allows 1e-5 relative.

### Thermal and DC

thermal (301), modules (489), transient (127) and adr (91) cover the default models
and explicit inputs in the headers. ADR coefficients use max(3e-8 absolute, 1e-3
relative) and predictions use 1e-6 absolute. The latter two tolerances follow
test_pvarray.py with an additional absolute floor for near-zero coefficients.

### Inverters

ac has 223 checks including measured and simulated fits and their AC predictions from the verified source
archive. Run tests/reference/ac.py with two arguments, a fresh output directory and
the extracted pvlib-0.16.1 directory containing tests/data. Use the same hash check.
NumPy warnings for zero voltage or power precede application of night limits.

### Clear sky

clear (306), linke (110) and detection (1565) adapt test_clearsky.py. Run detection.py
like ac.py with the extracted sdist path as a second argument. The detection fixture
uses local GHI from detect_clearsky_data.csv and fixed Linke 2.658197. Run linke_parity
with the optional binary grid path to exercise the stream reader on an actual export.

### Diode equations

diode (455) and roots (328) cover CEC, De Soto and PVsyst parameters and all four
solver paths. Fields ending in .i0 use 1e-22 A absolute plus 1e-12 relative.

### IV fits

curves (69), spec (40), iec (44) and multifit (298) cover upstream test_sde.py,
test_utils.py, test_desoto.py and test_pvsyst.py. For multifit.py install
statsmodels==0.15.0 alongside the pins. Each model uses 28 sweeps of 300 samples,
generated natively except the endpoint to preserve its sign. Relative limits for
multifit are 1e-5 De Soto and 1e-4 PVsyst. Require exact filter flags. Reference
saturation currents outside multifit use 1e-20 absolute plus 1e-9 relative. De Soto
datasheet shunt uses 1e-8 relative. The optional cec.py (6 checks) requires
NREL-PySAM==7.1.1.post1. PySAM 8.0.0 changed the fit and failed upstream test_cec.py.
Run multifit.py and cec.py separately with fresh output directories.

### Tracking

geometry (257) covers the tracking and shading suites with horizon, clipping
and limit cases. Fractional block counts follow upstream ceiling behaviour.

### Bifacial

Generate view and sheds as above. With solarfactors==1.6.1 generate factors separately. To check a real engine run factors_parity --emit request.txt, pipe that file through tools/solarfactors_engine.py and pass its ASCII output file to factors_parity --verify.

### Spectral models

modifiers, photons and bands adapt tests/spectrum. To additionally verify three ASTM photon energies pass pvlib/data/ASTMG173.csv from the sdist to photons_parity. Reproduce src/band_table.inc with tests/reference/band_table.py and a fresh output file.

### Snow, soiling and smoothing

losses and scaling reproduce cases from tests/test_{snow,soiling,scaling}.py. Include threshold, depth, missing and irregular series. The 10000-point pulse is checked at eight positions per scale.

### Local files

Run components and mapping as above. Run weather, stations, networks, radiation and pvgis with the extracted 0.16.1 sdist root as a second generator argument. Pass this root to each corresponding native executable and components_parity for additional original-file checks. For mapping_parity optionally pass the decompressed tests/data/bsrn-pay0616.dat.gz. No downloads in CTest. Reproduce src/{weather,station,network,radiation}_tables.inc with corresponding tests/reference/*_tables.py scripts, each taking one fresh file path.

### Dates

dates covers scalar DST rules, DJD examples, first available index and row normalization. Supply a Europe/Amsterdam transition table covering 2024 to dates_parity to repeat the offline checks with exported data.

### Composition

sites, arrays, systems, selection, pipeline and recovery verify individual array methods and composed power. Pass an exported altitude grid to sites_parity for four additional checks. Python emits known warnings for nighttime diode optimization and for GHI/DHI completion.

### Optional providers

The six transport suites above use mock responses only. Generate astronomy separately with ephem==4.2.1 and run `python tests/reference/check_ephem.py <astronomy_parity-executable>` for additional crossing-time checks. SPA C uses mock data only.

## Complete verification

Use the isolated CPython 3.12.1 environment above. Install the verification dependencies with `uv pip install --python "$env:JOB/ref" -r tests/reference/verification.txt`. Use that interpreter for the following commands. Verify the [pinned source archive](../../docs/inventory/README.md#reproduce) before extracting it in scratch.

From the C++ repository root run `python tests/reference/verify_all.py <extracted-pvlib-0.16.1-root> <new-scratch-directory>`. The destination must be absent and outside the checkout. This runs all 63 generators, including batch SPA and direct ModelChain stages, and reproduces eight source tables. It checks the file lists and compares SHA-256 for 138 files. It does not update the baseline.

From the extracted Python source root run `python -m pytest -q -p no:cacheprovider tests -m "not remote_data" --disable-warnings` to check the upstream baseline. Run CTest separately in each native configuration. See the [verification report](../../docs/port-status.md) for the extra checks requiring external files or engines.

## Parameterized upstream tests

Run the [separate pytest replay verification](../upstream/README.md) in addition to verify_all.py. The replay has its own ledger and negative control.
For the 444 follow-up cases, run the [ledger audit and original fixture comparisons](../upstream/README.md#reproduce-the-follow-up) as well. The native executables are built with the tests. The original data adapters require the pinned archive at verification time.
