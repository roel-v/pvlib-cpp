"""Adapt test_clearsky.py from pvlib 0.16.1."""
import numpy as np
import pandas as pd
from pvlib import clearsky as c, atmosphere
from scalar_cases import case, fields, save


def haurwitz(z):
    return c.haurwitz(pd.Series([float(z)])).ghi.iloc[0]


fields(c.ineichen,10.,1.,3.)
fields(c.simplified_solis,80)
fields(c.simplified_solis,-10)
for elev in [-20.,-.05,-.001,0.,.001,5.,10.,30.,50.,90.,np.nan]:
    z=90-elev
    am=atmosphere.get_relative_airmass(z)
    case(haurwitz,z)
    for tl in [3.,np.nan]:
        fields(c.ineichen,z,am,tl,700.,1367.,1)
    for aerosol in [.04999,.05,.1,.4]:
        fields(c.simplified_solis,elev,aerosol,.1,90000.,1370.)
    fields(c.bird,z,am,.15,.1,1.42)
    fields(c.bird,z,am,.2,.11,1.2,.27,90000.,1320.,.8,.4)
save()
