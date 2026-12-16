"""Adapt test_irradiance.py scalar and vector decomposition checks."""
import numpy as np
from pvlib import irradiance as ir
from scalar_cases import case, save, fields

for fn in (ir.erbs_driesse, ir.orgill_hollands, ir.boland, ir.louche, ir.disc):
    for args in [(0, 120, 1), (50, 85, 1), (1000, 10, 1), (1000, 10, 171),
                 (1038.62, 10.567, 175), (254.53, 72.469, 175), (3000, 0, 201),
                 (-1, 45, 366), (45, 87, 60), (45, 87.01, 60)]:
        fields(fn, *args)
for k in (.216, .792, .35, .75, .6):
    for d in (-1e-7, 0, 1e-7):
        fields(ir.erbs_driesse, (k+d)*1000, 0, None, 1000)
        fields(ir.orgill_hollands, (k+d)*1000, 0, 1, 1000)
        fields(ir.disc, (k+d)*ir.get_extra_radiation(1, 1370.), 0, 1)
for p in (None, 90000):
    fields(ir.disc, 45, 88, 60, p, .01, 89, 15)
fields(ir.boland, 600, 50, 90, 7, .5, .2, 85)
fields(ir.campbell_norman, 10, .5, 109764.21013135818, 1400)
for z in (0, 70, 85, 90, 91):
    fields(ir.campbell_norman, z, .6)


def dni(*args):
    return ir.dni(*(np.array([float(x)]) for x in args))[0]


for args in ((90,100,80,50), (100,90,100,50), (100,50,85,200), (100,50,70,50),
             (100,50,85,300), (50,50,88,0), (100,50,88,100)):
    case(dni, *args, 2)
for args in ((45, 600, 120, None), (45, 600, None, 700), (45, None, 120, 700),
             (85, 100, 50, None, 200)):
    fields(ir.complete_irradiance, *args, vector=True)
save()
