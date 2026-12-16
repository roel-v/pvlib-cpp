# Upstream notices

The numerical reference is [pvlib-python v0.16.1](https://github.com/pvlib/pvlib-python/tree/v0.16.1),
distributed under the [BSD 3-Clause license](https://github.com/pvlib/pvlib-python/blob/v0.16.1/LICENSE).
Include the unmodified upstream license and notices with translated source and binary distributions.
Trace each translated function to its original file and version. Check any additional file-level terms.

The separately distributed [SPA C implementation](https://midcdmz.nlr.gov/spa/) is excluded.
Original pvlib-cpp contributions are licensed under [BSD-3-Clause](LICENSE).

## JSON dependency

The weather readers and provider requests use [JSON for Modern C++](https://github.com/nlohmann/json)
under the [MIT license](https://github.com/nlohmann/json/blob/develop/LICENSE.MIT).
Include the dependency's copyright and license notice when distributing binaries that contain it.

## Numerical dependencies

Lambert W and polynomial evaluation use [Boost.Math](https://www.boost.org/libs/math/)
under the [Boost Software License 1.0](https://www.boost.org/LICENSE_1_0.txt).

The linear systems in parameter fitting use [Eigen](https://libeigen.gitlab.io/).
See Eigen's bundled notices and the [Mozilla Public License 2.0](https://www.mozilla.org/MPL/2.0/).

## Translation inventory

[LICENSE.pvlib](LICENSE.pvlib) is the unmodified LICENSE from the pvlib 0.16.1 wheel.
Retain it in source and reproduce it in binary distribution materials.
The translations in src/pvlib.cpp follow these v0.16.1 sources under pvlib/:

- [irradiance.py](https://github.com/pvlib/pvlib-python/blob/v0.16.1/pvlib/irradiance.py)
  supplies get_extra_radiation (Spencer), clearness_index, erbs, aoi_projection,
  beam_component, isotropic, get_ground_diffuse and get_total_irradiance
  (including the isotropic selection, aoi and poa_components arithmetic).
- solarposition.py supplies only _calculate_simple_day_angle. Degree conversions follow
  tools.py cosd and sind.
- temperature.py supplies pvsyst_cell and pvsystem.py supplies basic pvwatts_dc.

The synthetic vectors are outputs from the pinned Python implementation.
The upstream notices in [LICENSE.pvlib](LICENSE.pvlib) and [LICENSE.scipy](LICENSE.scipy) remain applicable to the respective derived work.

## Geometric SPA

The public call follows [solarposition.py](https://github.com/pvlib/pvlib-python/blob/v0.16.1/pvlib/solarposition.py)
get_solarposition and spa_python. The geometric path in src/spa.cpp translates the
Julian time, heliocentric, nutation, sidereal, geocentric and topocentric calculations
in [pvlib/spa.py](https://github.com/pvlib/pvlib-python/blob/v0.16.1/pvlib/spa.py).
That module credits Tony Lorenzo (@alorenzo175), Univ. of Arizona, 2015.
The algorithm follows Reda and Andreas, Solar Position Algorithm for Solar Radiation
Applications, NREL/TP-560-34302.

The table generator reads L0–L5, B0–B1, R0–R4 and both NUTATION arrays from the
0.16.1 Python wheel. It preserves row order and pairs the five argument multipliers
with the four amplitudes in each nutation row. The same LICENSE.pvlib notice applies.
The separate SPA C distribution supplied neither code nor data.

## Extended scalar port

The same LICENSE.pvlib covers translations of the six degree helpers from tools.py,
all twelve atmosphere.py scalar calculations and coefficients, solarposition.py
analytical formulas, UTC events, Earth distance, ephemeris and spa_python wrapper,
and spa.py scalar intermediates, delta T polynomials, refraction and event interpolation.
The public headers follow their upstream module names. Test inputs and cases are
adapted from the 0.16.1 Python sdist tests/test_atmosphere.py, tests/test_solarposition.py
and tests/test_spa.py. Degree-domain tests also check mathematical identities exercised
by NumPy 2.5.5 test_umath.py. No NumPy implementation is included.

The irradiance extension translates albedo.py, irradiance.py, their lookup tables
and numerical cases in test_albedo.py and test_irradiance.py under LICENSE.pvlib.
The bisection and quadratic spline implementations are local implementations tested
against pvlib results using SciPy. No SciPy source is bundled.

## Incidence modifiers

The iam.py translation and test_iam.py cases are from pvlib-python 0.16.1
under LICENSE.pvlib. The bounded search implementation in src/calibration.cpp
follows SciPy 1.18.1 scipy/optimize/_optimize.py. See LICENSE.scipy for its
BSD terms and include that notice in binary distributions.

The thermal and DC extension translates temperature.py, pvsystem.py, pvarray.py,
spectrum/mismatch.py and ivtools/utils.py, including Huld coefficients, and adapts
test_temperature.py, test_pvsystem.py, test_pvarray.py and the numerical SAPM fixture
in tests/conftest.py from pvlib-python 0.16.1 under LICENSE.pvlib.

The AC extension translates inverter.py and transformer.py and adapts test_inverter.py,
test_transformer.py, tests/conftest.py and tests/data/inverter_fit_snl_{meas,sim}.csv
from pvlib-python 0.16.1 under LICENSE.pvlib.

Clear-sky calculations, detection and grid indexing are derived from clearsky.py
and tools.py and tests/test_clearsky.py including tests/data/detect_clearsky_data.csv
under LICENSE.pvlib. Small monthly samples are from pvlib 0.16.1 LinkeTurbidities.h5.
See the upstream reference to Aerosol optical depth and Linke turbidity climatology.
The full grid is not bundled. Review data rights before publishing any grid samples.

Single-diode routines translate pvsystem.py, singlediode.py, ivtools/utils.py
and tests/test_singlediode.py, tests/test_pvsystem.py and tests/conftest.py
under LICENSE.pvlib. Elementwise searches follow SciPy 1.18.1
scipy/optimize/_chandrupatla.py under LICENSE.scipy.

IV fitting translates ivtools/sde.py, utils.py, sdm and related tests from
pvlib-python 0.16.1 under LICENSE.pvlib. Robust regression is a local Huber fit.
The optional CEC adapter calls the external SSC 6parsolve API. No SSC binary or
source is included. Verification used NREL-PySAM 7.1.1.post1 with double precision.

The row geometry extension translates shading.py, tracking.py and selected
test_shading.py and test_tracking.py cases under LICENSE.pvlib (0.16.1).

Bifacial implementations and fixtures derive from pvlib/bifacial/{utils,loss_models,ants2d,infinite_sheds,pvfactors}.py and tests/bifacial (LICENSE.pvlib). Optional solarfactors 1.6.1 is external.

Spectrum code, band constants and tests derive from pvlib-python 0.16.1 spectrum/{mismatch,response,irradiance,spectrl2}.py and tests/spectrum under LICENSE.pvlib. ASTM data is caller supplied.

Loss and wavelet translations and fixtures use pvlib 0.16.1 snow.py, soiling.py, scaling.py and matching tests (LICENSE.pvlib).

Local data readers and mappings adapt pvlib-python 0.16.1 iotools modules, pvsystem.retrieve_sam and tests/iotools and tests/test_pvsystem.py (LICENSE.pvlib). Schema tables carry that notice. Supply external databases and weather files separately.

Calendar and normalization functions and tests derive from pvlib tools.py and tests/test_tools.py. Optional zone export reads external tzdata 2026.6 through Python zoneinfo.

Location, array, system and chain implementations and data adapt pvlib location.py, pvsystem.py, temperature.py and modelchain.py, tests/test_location.py, tests/test_pvsystem.py, tests/test_modelchain.py and tests/conftest.py under LICENSE.pvlib. Altitude.h5 remains external.

Provider and ephemeris adapters adapt pvlib-python 0.16.1 iotools, solarposition.py and corresponding tests (LICENSE.pvlib). Optional ephem 4.2.1 is external. No separately licensed SPA C source or binaries are included.

The node ledger, numerical replay and state assertions in tests/upstream, tests/upstream.cpp and tests/reference/{observe,replay,state_cases,verify_upstream}.py adapt the pvlib-python 0.16.1 pytest suite, its public fixtures and outputs under LICENSE.pvlib. The original source archive and full Python test environment remain external.
Further adaptations of the same BSD-licensed suite appear in tests/{remaining,original_series,original_files,stages,astronomy}.cpp, tests/reference/{original_series,original_files}.py and tests/upstream/remaining.tsv. See LICENSE.pvlib. Original numerical and weather inputs for the optional comparisons remain in the separately obtained upstream distribution.
