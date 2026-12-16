"""Scalar cases adapted from tests/test_atmosphere.py (LICENSE.pvlib)."""
from itertools import product
import numpy as np
from scalar_cases import case, save
from pvlib import atmosphere as a

for pressure in [10000, 90000, 101325]:
    case(a.pres2alt, pressure)
for altitude in [-100, 0, 1000, 8000]:
    case(a.alt2pres, altitude)
for model, z in product(a.AIRMASS_MODELS, [100, 90, 89.9, 80, 0, 45, 87]):
    case(a.get_relative_airmass, z, model)
case(a.get_relative_airmass, 10)
case(a.get_relative_airmass, 80, "Young1994")
for am in [float("nan"), 40, 2, .999]:
    case(a.get_absolute_airmass, am)
    case(a.get_absolute_airmass, am, 90000)
for t, rh in product([0, 20, 40], [0, 30, 100]):
    case(a.gueymard94_pw, t, rh)
for t, td in zip([20, 25, 30, 15, 10], [15, 20, 25, 12, 8]):
    for coeff in [(), ((6.1094, 17.625, 243.04),)]:
        case(a.rh_from_tdew, t, td, *coeff)
        case(a.tdew_from_rh, t, a.rh_from_tdew(t, td, *coeff), *coeff)
case(a.tdew_from_rh, 15, 0)
for args in product([1, 3, 5], [0, 2.5, 5], [0, .1, 1]):
    case(a.kasten96_lt, *args)
case(a.angstrom_alpha, .15, 550, .05, 1240)
case(a.angstrom_aod_at_lambda, .15, 550)
case(a.angstrom_aod_at_lambda, .15, 550, 1.3513924317859232)
case(a.angstrom_aod_at_lambda, .15, 550, 1.14, 900)
case(a.bird_hulstrom80_aod_bb, .22072480948195175, .1614279181106312)
for args in [(10, -2, 5), (-10, 2, 5), (5, 4, 5), (7, 6, 10), (10, 8, 20), (12, 10, 30)]:
    case(a.windspeed_powerlaw, *map(np.float64, args), .06)
for surface in a.HELLMANN_SURFACE_EXPONENTS:
    case(a.windspeed_powerlaw, 10, 5, 10, None, surface)
save()
