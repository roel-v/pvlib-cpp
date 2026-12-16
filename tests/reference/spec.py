"""Adapt test_desoto.py and test_pvsyst.py from pvlib 0.16.1."""
from pvlib.ivtools import sdm
from scalar_cases import case, fields, save


def fit_desoto(*args):
    return sdm.fit_desoto(*args)[0]


for p in [(31.,8.71,38.3,9.43,.005658,-.13788,60),
          (31.,8.71,38.3,9.43,.005658,-.13788,60,1.121,-.0002677,25,950)]:
    fields(fit_desoto,*p)
    fields(sdm.fit_desoto_batzelis,*p[:6])
fields(sdm.fit_desoto_batzelis,42.57,15.27,50.26,15.98,.007351,-.120624)
case(sdm.pvsyst_temperature_coeff,0.,1.1,0.,6.,5.e-9,200.,2000.,.5,60)
case(sdm.pvsyst_temperature_coeff,.001,1.05,.001,6.,5.e-9,300.,1000.,.5,60)
save()
