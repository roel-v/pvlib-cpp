"""Adapt test_albedo.py and test_irradiance.py (pvlib 0.16.1)."""
from itertools import product
import numpy as np
from pvlib import albedo as a, irradiance as ir
from scalar_cases import case, save

for surface, elevation in product(a.WATER_COLOR_COEFFS, [-60, 0, 20, 60, 90]):
    case(a.inland_water_dvoracek, elevation, surface)
for args in zip([-50, 0, 20, 60, 90], [.1, .1, .2, .3, .4], [.3, .3, .8, 1.5, 2]):
    case(a.inland_water_dvoracek, args[0], None, *args[1:])
for surface in a.SURFACE_ALBEDOS:
    case(ir.get_ground_diffuse, 40, 750, .25, surface)

extra = 1321.1655834833093
inputs = [(0., 0., 0., 124.0390863, 352.69550699),
          (79.73860422, 316.1949056, 40.46149818, 82.85457044, 66.71410338),
          (1042.48031487, 939.95469881, 118.45831879, 10.56413562, 144.76567754),
          (257.20751138, 646.22886049, 62.03376265, 72.41687122, 287.04104128),
          (900, 850, 100, 20, 180), (10, 5, 10, 90, 180), (1400, 1400, 25, 30, 180)]
for tilt, (ghi, dni, dhi, z, az) in product((0, 40, 90, 180), inputs):
    case(ir.aoi, tilt, 180, z, az)
    case(ir.klucher, tilt, 180, np.float64(dhi), np.float64(ghi), z, az)
    case(ir.haydavies, tilt, 180, dhi, dni, extra, z, az)
    case(ir.reindl, tilt, 180, dhi, dni, ghi, extra, z, az)
    case(ir.king, tilt, dhi, ghi, z)
case(ir.haydavies, 40, 180, 200, 700, extra, None, None, .75)
case(ir.aoi, 89.26778228223463, 60.932028605997004, 89.26778228223463, 60.932028605997004)
for x, y in product(np.array([-1., 0., 1., 500., 1000., np.nan]), repeat=2):
    case(ir.clearsky_index, x, y)
for kt, am in product([-.1, 0, .5, 1, 2], [.5, 1, 5, 10]):
    case(ir.clearness_index_zenith_independent, kt, am)
for z, f in product([90, 85, 75, 60, 40, 30, 10, 0], [.01, .1, .3, .6, .8, .99]):
    case(ir.diffuse_par_spitters, z, f)
save()
