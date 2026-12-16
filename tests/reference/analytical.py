"""Adapt test_solarposition.py analytical checks, especially PR 431."""
import numpy as np
from scalar_cases import case, save
from pvlib import solarposition as sp

for day in [1, *range(5, 366, 5), 366]:
    for fn in (sp.equation_of_time_spencer71, sp.equation_of_time_pvcdrom,
               sp.declination_spencer71, sp.declination_cooper69):
        case(fn, day)
angles = [(0, -180, -20), (0, 0, -5), (0, 0, 0), (0, 0, 15), (0, 180, 20),
          (30, 0, -20), (30, 0, -5), (30, 0, 0), (30, 180, 5), (30, 0, 10),
          (-30, 0, -20), (-30, 0, -15), (-30, 0, 0), (-30, -180, 5), (-30, 180, 10)]
for args in np.radians(angles):
    case(sp.solar_zenith_analytical, *args)
    case(sp.solar_azimuth_analytical, *args, sp.solar_zenith_analytical(*args))
for day in (1, 80, 172, 266, 355):
    for hour in range(-180, 180, 15):
        args = np.radians(37.8), np.radians(hour), sp.declination_spencer71(day)
        case(sp.solar_zenith_analytical, *args)
        case(sp.solar_azimuth_analytical, *args, sp.solar_zenith_analytical(*args))
save()
