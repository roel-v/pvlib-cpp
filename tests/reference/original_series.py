"""Compare native outputs on the original pvlib-python 0.16.1 fixtures (LICENSE.pvlib)."""

import datetime
import subprocess
import sys

import numpy as np
import pandas as pd
import pvlib
from pvlib.ivtools import sde, utils

exe, root = sys.argv[1:]
assert pvlib.__version__ == "0.16.1"
sys.path.insert(0, root)
from tests.ivtools import test_sde, test_utils

from tests import test_scaling
from tests import test_soiling as soil
from tests import test_temperature as temp


def check(mode, data, expected, options=(), before=(), rtol=1.0e-10):
    rows = np.column_stack(data)
    payload = (
        " ".join(map(str, [mode, len(rows), *before, *rows.flatten(), *options])) + "\n"
    )
    out = subprocess.run(
        [exe], input=payload, text=True, stdout=subprocess.PIPE, check=True
    )
    actual = np.array([float(x) for x in out.stdout.split()])
    np.testing.assert_equal(actual.shape, np.shape(expected))
    np.testing.assert_allclose(actual, expected, rtol=rtol, atol=1.0e-10, err_msg=mode)
    print(mode, len(actual))


def seconds(series):
    return (series.index - series.index[0]).total_seconds()


for name, noct in [("rackmount", 45), ("roofmount", 49)]:
    frame = temp._read_pvwatts_8760(
        temp.TESTS_DATA_DIR / f"pvwatts_8760_{name}.csv"
    ).iloc[:168]
    inputs = [
        frame[x]
        for x in [
            "Plane of Array Irradiance (W/m^2)",
            "Ambient Temperature (C)",
            "Wind Speed (m/s)",
        ]
    ]
    check(
        "fuentes",
        [seconds(frame), *inputs],
        pvlib.temperature.fuentes(*inputs, noct),
        before=[noct],
    )

rain = soil.greensboro_rain.__wrapped__()
for wash, dry, initial in [
    (False, False, 0),
    (True, False, 0),
    (False, True, 0),
    (False, True, 0.1),
]:
    r = rain * 0 if dry else rain
    dates = [datetime.date(1990, 2, 15)] if wash else None
    t = seconds(r)
    w = t[list(r.index.date).index(dates[0])] if wash else -1
    check(
        "kimber",
        [t, r],
        pvlib.soiling.kimber(r, manual_wash_dates=dates, initial_soiling=initial),
        [w, initial],
    )

for threshold, tilt, fine, vf, hours in [
    (10, 0, 1, 1e-5, 1),
    (0.5, 0, 1, 0.0001, 3),
    (0.5, 0, 0.01, 0, 1),
    (0.5, 50, 1, 0.0001, 2),
]:
    r = soil.rainfall_input.__wrapped__()
    if tilt:
        r.index = soil.expected_output_3.__wrapped__().index
    kwargs = (
        {
            "depo_veloc": {"2_5": vf, "10": 0.0001},
            "rain_accum_period": pd.Timedelta(hours=hours),
        }
        if vf
        else {}
    )
    check(
        "hsu",
        [seconds(r), r],
        pvlib.soiling.hsu(r, threshold, tilt, fine, 2 * fine, **kwargs),
        [threshold, tilt, fine, vf, hours * 3600],
    )

for case in ["default", "points", "limits", "order", "endpoints"]:
    v, i = test_utils.v_array.__wrapped__(), test_utils.i_array.__wrapped__()
    points = 4 if case == "points" else 3
    if case == "points":
        i[3] = 8.1
    if case == "endpoints":
        v = np.append(v, [0.001, 0.6201])
        i = np.append(i, [8.0939756, 0.000710653445])
    limits = (0.85, 1.1) if case == "limits" else (0.75, 1.15)
    order = 3 if case == "order" else 4
    a = utils.astm_e1036(
        v,
        i,
        imax_limits=limits,
        vmax_limits=limits,
        voc_points=points,
        isc_points=points,
        mp_fit_order=order,
    )
    check(
        "astm",
        [v, i],
        [a[k] for k in ("voc", "isc", "vmp", "imp", "pmp", "ff")],
        [points, order, *limits],
        rtol=1e-6,
    )

v1, i1, v2, i2 = test_sde.get_bad_iv_curves.__wrapped__()
for v, i in [(v1, i1), (v2, i2)]:
    check("sandia", [v, i], sde.fit_sandia_simple(v, i), rtol=1e-5)
iv = np.loadtxt(test_utils.TESTS_DATA_DIR / "ivtools_numdiff.csv", delimiter=",")
check("derivative", [iv[:, 1], iv[:, 0]], iv[2:-2, 2], rtol=1e-5)
impulse = test_scaling.clear_sky_index.__wrapped__()
positions = test_scaling.positions.__wrapped__()
speed = test_scaling.cloud_speed
for interval in (0.5, 1, 60):
    smooth, bands, times = pvlib.scaling.wvm(impulse, positions, speed, interval)
    check(
        "wavelet",
        [impulse],
        np.concatenate([times, smooth, bands.flatten(), impulse]),
        before=[interval, speed, len(positions), *positions.flatten()],
    )
