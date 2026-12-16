"""Adapted from tests/spectrum/test_mismatch.py in pvlib 0.16.1."""
from pvlib import spectrum as s
from scalar_cases import case, save, rows


def spectral_factor_firstsolar(*args):
    return s.spectral_factor_firstsolar(*args).item()


for f, names, n, inputs in [
    (spectral_factor_firstsolar, "cdte monosi xsi polysi multisi cigs ASI", 6,
     [(p, a) for p in (1, 3, 5) for a in (1, 3, 5)] + [(0, .1), (8, 15), (10, 5)]),
    (s.spectral_factor_caballero, "cdte monosi multisi cigs asi perovskite", 12,
     [(1, 3, .084), (3, 5, .2)]),
    (s.spectral_factor_jrc, "MULTISI cdte", 3, [(1.5, 1), (5, .4)]),
    (s.spectral_factor_pvspec, "multisi monosi fs4-2 fs4-1 cigs ASI", 3,
     [(1, 0), (3, .8)]),
    (s.spectral_factor_polo, "cdte monosi cigs asi", 9,
     [(1, 3, .084, 95, 101325), (3, 5, .2, 20, 85000)])]:
    for name in names.split():
        for args in inputs:
            case(f, *args, name)
    case(f, *inputs[0], None, tuple(i / 10 for i in range(1, n+1)))
case(spectral_factor_firstsolar, .1, 20, "cdte", None, .5, 7, .8, 5)
rows[-1] = rows[-1].replace('std::nullopt', '{}')
save()
