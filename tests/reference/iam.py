"""Adapt test_iam.py from pvlib 0.16.1 and add a signed incidence grid."""
import numpy as np
from pvlib import iam
from scalar_cases import case, fields, save


def physical(a, n, k, length, ar):
    return iam.physical(a, n, k, length, n_ar=ar)


def sapm(a, b, upper=None):
    return iam.sapm(a, dict(zip(("B0","B1","B2","B3","B4","B5"),b)), upper)


for a in [-90., -67.5, -45., -22.5, 0., 22.5, 45., 67.5, 89., 90., 100., np.nan,
          *range(-95,96,10)]:
    for fn in [iam.ashrae, iam.physical, iam.martin_ruiz, iam.schlick]:
        case(fn, a)
    case(physical, a, 1, 4, 0, None)
    for ar in [1, 1.29, 1.526]:
        case(physical, a, 1.526, 4, .002, ar)
    case(sapm, a, (1, .001, -.00002, 0, 0, -1e-10), 1.01)
for b in [5, -5]:
    case(sapm, 1, (b,0,0,0,0,0))
    case(sapm, 1, (b,0,0,0,0,0), 1)
for t in [*range(0,181,10),np.nan]:
    fields(iam.martin_ruiz_diffuse,t)
    fields(iam.martin_ruiz_diffuse,t,.2,.4,-.05)
    fields(iam.schlick_diffuse,t)
save()
