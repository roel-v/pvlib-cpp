"""pvlib test_irradiance.py Perez and transposition cases."""
import numpy as np
from scalar_cases import case, fields, save
from pvlib import irradiance as ir

for model in ("allsitescomposite1990", "allsitescomposite1988", "sandiacomposite1988",
              "usacomposite1988", "france1988", "phoenix1988", "elmonte1988", "osage1988",
              "albuquerque1988", "capecanaveral1988", "albany1988"):
    for ratio in (.01, .1, .3, .7, 1, 2, 4, 7):
        case(ir.perez, 40, 180, 100, 100*ratio, 1321, 0, 144, 1, model)
case(ir.perez, 40, 180, 118.45831879, 939.95469881, 1321.1655834833093, 10.56413562,
     144.76567754, 1.01688136)
case(ir.perez, 30, 180, 0., 800., 1400., 40., 120., 1.5)
case(ir.perez_driesse, 40, 180, 118.458, 939.954, 1321.165, 10.564, 144.765, 1.016)
for knot in (.061, .187, .333, .487, .643, .778, .839):
    for d in (-1e-8, 0, 1e-8):
        x = knot+d
        case(ir.perez_driesse, 40, 180, 800*(1-x), 800*x, 1360, 0, 180)
for z, dni, dhi, am in [(100, 0, 0, np.nan), (89.99, 5, 10, 37), (85, 200, 30, 10),
                         (40, 600, 150, 1.3), (10, 1000, 110, 1.01)]:
    args = (40, 180, z, 120, dni, np.float64(dhi+dni*max(0,np.cos(np.radians(z)))), np.float64(dhi))
    for model in ("isotropic", "haydavies", "reindl", "perez", "perez-driesse", "klucher", "king"):
        case(ir.get_sky_diffuse, *args, 1360, None, model)
        fields(ir.get_total_irradiance, *args, 1360, am, .2, None, model)
        if model not in ("klucher", "king"):
            fields(ir.get_sky_diffuse, *args, 1360, am, model, return_components=True)
    fields(ir.poa_components, 60, dni, dhi, 10)
save()
