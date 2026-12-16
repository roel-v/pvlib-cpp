"""Generate geometric positions with the pinned public Python API."""
from hashlib import sha256
from itertools import product
from pathlib import Path
import math
import sys

import pandas as pd
import pvlib

if pvlib.__version__ != "0.16.1":
    raise RuntimeError("Review upstream changes before changing the pin")
out = Path(sys.argv[1])
out.mkdir()
manifest = ["# pvlib-python v0.16.1 get_solarposition | file rows sha256"]


def save(name, groups):
    rows = []
    for dates, lat, lon, *options in groups:
        utc = pd.to_datetime(dates, utc=True, format="mixed")
        kwargs = dict(zip(("altitude", "delta_t"), options))
        data = pvlib.solarposition.get_solarposition(utc, lat, lon, **kwargs)
        if not data.index.equals(utc):
            raise ValueError("Time alignment")
        for date, result in data.iterrows():
            values = [date.timestamp(), lat, lon, kwargs.get("altitude", 0),
                      kwargs.get("delta_t", 67), result.zenith, result.elevation, result.azimuth]
            if not all(map(math.isfinite, values)):
                raise ValueError(date)
            # Floating literals prevent unsigned negation of pre-1902 seconds on MSVC.
            inputs = ", ".join([repr(values[0]), *(format(x, ".17g") for x in values[1:5])])
            outputs = ", ".join(format(x, ".17g") for x in values[5:])
            numbers = f"{inputs}, {{{outputs}}}"
            rows.append(f"{{{len(rows)}, {len(options)}, {numbers}}},")
    content = ("\n".join(rows) + "\n").encode("ascii")
    (out / name).write_bytes(content)
    manifest.append(f"{name} {len(rows)} {sha256(content).hexdigest()}")


noon = ["2000-01-01 12:00:00"]
save("cases.inc", [
    (["1969-12-31 23:59:59.5", "1970-01-01", "1970-01-01 00:00:00.5"], 0, 0),
    (noon, -23.0324, .82131205),  # near zenith
    (noon, -45, .821), (noon, -45, .822),  # across north
    (noon, 45, 0), (noon, 45, 0, 0, 67), (noon, 45, 0, 5000),
    (noon, 45, 0, 0, 0), (noon, 45, 0, 0, 100),
    (["2024-02-29 23:59:59.125", "2024-03-01"], -35, 155, -400, 69.2),
    (["2024-03-20 06:07:00", "2024-03-20 06:08:00"], 0, 0),
    (["2024-06-20", "2024-12-21"], 90, 180),
    (["2024-06-20", "2024-12-21"], -90, -180),
])
dates = [f"{date} {hour:02}:00:00" for date, hour in product(
    ("1900-01-01", "2024-03-20", "2024-06-20", "2024-09-22", "2024-12-21", "2100-01-01"),
    range(0, 24, 4))]
save("grid.inc", ((dates, lat, lon, altitude, dt)
                  for lat, lon, (altitude, dt) in product(
                      (-75, -30, 0, 30, 75), (-180, -90, 0, 90, 180),
                      ((0, 67), (3000, 70.5)))))
(out / "manifest.txt").write_bytes(("\n".join(manifest) + "\n").encode("ascii"))
