"""Generate synthetic native test rows into a new directory."""
import hashlib
import itertools
import math
from pathlib import Path
import sys

import pvlib
from pvlib import irradiance as ir
from pvlib.temperature import pvsyst_cell
from pvlib.pvsystem import pvwatts_dc

if pvlib.__version__ != "0.16.1":
    raise RuntimeError("Review upstream changes before changing the pin")
out = Path(sys.argv[1])
out.mkdir()
manifest = ["# pvlib-python v0.16.1 | file rows sha256"]
rows = []


def save(name):
    data = ("\n".join(rows) + "\n").encode("ascii")
    (out / name).write_bytes(data)
    manifest.append(f"{name} {len(rows)} {hashlib.sha256(data).hexdigest()}")
    rows.clear()


def numbers(values):
    values = tuple(values)
    if not all(math.isfinite(float(x)) for x in values):
        raise ValueError(values)
    return ", ".join(format(float(x), ".17g") for x in values)


poa_keys = "poa_global poa_direct poa_diffuse poa_sky_diffuse poa_ground_diffuse".split()


def cases(fn, inputs):
    for index, args in enumerate(inputs):
        if fn is ir.get_total_irradiance and len(args) == 8:
            value = fn(*args[:7], albedo=args[7])
        else:
            value = fn(*args)
        if fn is ir.erbs:
            expected = "Erbs{" + numbers(value[k] for k in ("dni", "dhi", "kt")) + "}"
        elif fn is ir.get_total_irradiance:
            expected = "Poa{" + numbers(value[k] for k in poa_keys) + "}"
        else:
            expected = numbers([value])
        name = fn.__name__
        rows.append(f'check("{name}", {index}, {name}({numbers(args)}), {expected});')


floor_angle = math.degrees(math.acos(.065))
cases(ir.get_extra_radiation, [(1,), (60,), (172,), (366,), (200, 1361)])
cases(ir.clearness_index, [(-5, 40, 1300), (0, 0, 1300), (700, 45, 1360),
                           (3000, 0, 1300), (150, 89, 1300), (150, 89, 1300, .1, .9)])
edges = []
for k in (.22, .8):
    for delta in (-1e-8, 0, 1e-8):
        args = ((k + delta) * ir.get_extra_radiation(1), 0, 1)
        if delta == 0 and ir.erbs(*args)["kt"] != k:
            raise ValueError("missed exact breakpoint")
        edges.append(args)
for z in (floor_angle, 87):
    edges.extend((45, z + d, 60) for d in (-1e-6, 0, 1e-6))
cases(ir.erbs, edges + [(-1, 50, 1), (0, 90, 366), (1600, 20, 366), (20, 100, 1),
                        (45, 88, 60), (45, 88, 60, .03, 89), (45, 85, 60, .1, 84)])
angles = [(0, 0, 0, 0), (90, 0, 60, 180), (35, 359, 40, 1),
          (35, -1, 40, 1), (30, 180, 30, 180), (180, 0, 0, 0)]
cases(ir.aoi_projection, angles)
cases(ir.beam_component, [a + (900,) for a in angles] + [(0, 0, 0, 0, 0)])
cases(ir.isotropic, [(0, 0), (0, 100), (35, 230), (180, 900)])
cases(ir.get_ground_diffuse, [(0, 800), (30, 800), (90, 800, 0), (180, 1300, 1)])
cases(ir.get_total_irradiance, [a + (900, 750, 150) for a in angles]
      + [(45, 30, 50, 90, 650, 540, 130, .7)])
cases(pvsyst_cell, [(0, -10), (1000, 25), (1000, 25, 10), (800, 15, 0, 22, 6, .2, .95),
                    (800, 15, 5, 22, 6, .2, .95), (1400, 45, 1, 29, 0, 1, 0)])
cases(pvwatts_dc, [(0, 25, 400, -.004), (1000, 25, 400, -.004), (1200, -10, 500, -.003),
                   (650, 80, 320, -.004, 20), (900, 85, 400, -.02)])
save("scalar.inc")


def chain(day, z, az, tilt, facing, ghi, air, factor):
    sun = ir.erbs(ghi, z, day)
    plane = ir.get_total_irradiance(tilt, facing, z, az, sun["dni"], ghi, sun["dhi"])
    cell = pvsyst_cell(plane["poa_global"], air)
    dc = pvwatts_dc(plane["poa_global"] * factor, cell, 400, -.004)
    inputs = numbers([day, z, az, tilt, facing, ghi, air, factor])
    outputs = numbers([plane["poa_global"], cell, dc])
    rows.append(f"{{{len(rows)}, {inputs}, {outputs}}},")


chain(172, 35, 165, 30, 180, 800, 20, .95)
chain(60, 87, 359, 75, 1, 45, -5, .8)
chain(366, 110, 0, 90, 180, 0, 10, 1)
save("chain.inc")
for day, z, az, tilt, ghi in itertools.product(
        (1, 60, 172, 366), (0, 30, 65, floor_angle, 87, 87.01, 90, 110),
        (1, 180), (0, 35, 90), (0, 45, 500, 1200)):
    chain(day, z, az, tilt, 180, ghi, 15, .95)
save("grid.inc")
(out / "manifest.txt").write_bytes(("\n".join(manifest) + "\n").encode("ascii"))
