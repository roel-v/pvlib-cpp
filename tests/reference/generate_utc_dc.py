"""Generate complete synthetic UTC-to-DC paths using pvlib-python."""
from hashlib import sha256
from itertools import product
from pathlib import Path
import math
import sys

import pandas as pd
import pvlib
from pvlib import irradiance as ir

if pvlib.__version__ != "0.16.1":
    raise RuntimeError("Review upstream changes before changing the pin")
out = Path(sys.argv[1])
out.mkdir()
manifest = ["# pvlib-python v0.16.1 UTC to DC | file rows sha256"]


def numbers(values):
    if not all(math.isfinite(x) for x in values):
        raise ValueError(values)
    return ", ".join(format(x, ".17g") for x in values)


def save(name, scenarios):
    rows = []
    for stamp, lat, lon, tilt, facing, ghi, air, wind, factor, custom in scenarios:
        utc = pd.Timestamp(stamp, tz="UTC")
        location = dict(altitude=1500, delta_t=69.2) if custom else {}
        position = pvlib.solarposition.get_solarposition(pd.DatetimeIndex([utc]), lat, lon,
                                                        **location).iloc[0]
        if position.name != utc:
            raise ValueError("UTC alignment")
        z, az = position.zenith, position.azimuth
        split = ir.erbs(ghi, z, utc)
        sky = dict(albedo=.6) if custom else {}
        plane = ir.get_total_irradiance(tilt, facing, z, az, split["dni"], ghi, split["dhi"],
                                        **sky)
        thermal = dict(u_c=22, u_v=6, module_efficiency=.2, alpha_absorption=.95) if custom else {}
        cell = pvlib.temperature.pvsyst_cell(plane["poa_global"], air, wind, **thermal)
        effective = factor * plane["poa_global"]
        electrical = (520, -.003, 20) if custom else (400, -.004)
        dc = pvlib.pvsystem.pvwatts_dc(effective, cell, *electrical)
        inputs = numbers([lat, lon, tilt, facing, ghi, air, wind, factor])
        expected = numbers([z, az, split["kt"], split["dni"], split["dhi"],
                            plane["poa_direct"], plane["poa_sky_diffuse"],
                            plane["poa_ground_diffuse"], plane["poa_diffuse"],
                            plane["poa_global"], cell, effective, dc])
        rows.append(f"{{{len(rows)}, {int(custom)}, {utc.timestamp()!r}, {inputs}, "
                    f"{utc.day_of_year}, {{{expected}}}}},")
    data = ("\n".join(rows) + "\n").encode("ascii")
    (out / name).write_bytes(data)
    manifest.append(f"{name} {len(rows)} {sha256(data).hexdigest()}")


save("cases.inc", [
    ("2024-06-20 12:00", 45, 0, 30, 180, 850, 25, 1, .95, False),
    ("2024-06-20 12:00", 45, 0, 30, 180, 850, 25, 1, .95, True),
    ("2024-06-20 12:00", 45, 0, 30, 180, 850, 25, 8, .95, True),
    ("2024-06-20 12:00", 45, 0, 90, 0, 850, 25, 1, 1, False),
    ("2024-06-20 00:00", 45, 0, 30, 180, 0, 10, 0, 1, False),
    ("2024-03-20 06:19", 0, 0, 75, 90, 45, 5, 2, .8, False),
    ("2024-03-20 06:20", 0, 0, 75, 90, 45, 5, 2, .8, False),
    ("2024-02-29 23:59:59.5", -35, 155, 25, 359, 620, 32, 4, .9, True),
    ("2024-03-01 00:00", -35, 155, 25, 359, 620, 32, 4, .9, True),
    ("2024-12-31 23:59:59.5", -30, 180, 15, 0, 1200, 40, 0, .98, False),
    ("2025-01-01 00:00", -30, 180, 15, 0, 1200, 40, 0, .98, False),
    ("2000-01-01 12:00", -23.0324, .82131205, 35, 180, 900, 20, 1, .95, False),
])


def grid():
    sites = [(-70, -90, 0), (-30, 90, 0), (0, 180, 90), (50, 0, 180), (75, 0, 180)]
    for (lat, lon, facing), date, hour, custom in product(
            sites, ("03-20", "06-20", "09-22", "12-21"), range(0, 24, 3), (False, True)):
        # Synthetic forcing, including nonzero GHI at some below-horizon positions.
        ghi = (0, 0, 40, 450, 950, 520, 30, 0)[int((hour + lon/15) % 24 // 3)]
        yield (f"2024-{date} {hour:02}:00", lat, lon, 40, facing, ghi,
               20 - abs(lat)/2, 4, .92, custom)


save("grid.inc", grid())
(out / "manifest.txt").write_bytes(("\n".join(manifest) + "\n").encode("ascii"))
