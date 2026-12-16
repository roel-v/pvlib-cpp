"""Compare complete sdist weather tables with the native original_files executable."""

import gzip
import io
import subprocess
import sys
from pathlib import Path
from unittest.mock import Mock, patch

import numpy as np
import pandas as pd
import pvlib
from pvlib import iotools as pv

assert pvlib.__version__ == "0.16.1"
exe, source, scratch = map(Path, sys.argv[1:])
d = source / "tests/data"
lib = source / "pvlib/data"
scratch.mkdir()
failures = []
count = rows = columns = 0


def compare(name, path, option="", **kwargs):
    global count, rows, columns
    mapped = kwargs.get("map_variables", True)
    result = subprocess.run(
        [exe, path, name, str(int(mapped)), option], capture_output=True, check=False
    )
    try:
        if result.returncode:
            raise ValueError(f"{result.returncode} {result.stderr[:120]}")
        if "short_header" in path.name:
            with patch("requests.get", return_value=Mock(text=path.read_text())):
                date = pd.Timestamp("2019-11-15", tz="Etc/GMT+6")
                expected = pv.read_midc_raw_data_from_nrel("", date, date)
        else:
            expected = getattr(pv, name)(path, **kwargs)
        if isinstance(expected, tuple):
            expected = expected[0]
        names = result.stdout.split(b"\n", 1)[0].decode().rstrip("\r").split("\t")
        assert names[1:] == list(expected.columns), (
            names[1:5],
            list(expected.columns[:4]),
        )
        if expected.empty:
            assert len(result.stdout.splitlines()) == 1
        else:
            actual = pd.read_csv(io.BytesIO(result.stdout), sep="\t", quoting=3)
            assert len(actual) == len(expected)
            np.testing.assert_array_equal(
                actual.iloc[:, 0], expected.index.as_unit("s").asi8
            )
            for i, c in enumerate(expected.columns):
                y = expected.iloc[:, i]
                if pd.api.types.is_numeric_dtype(y):
                    x = pd.to_numeric(actual.iloc[:, i + 1], errors="raise").to_numpy(
                        dtype=float
                    )
                    np.testing.assert_allclose(
                        x,
                        y.to_numpy(dtype=float),
                        atol=1e-10,
                        rtol=1e-12,
                        equal_nan=True,
                        err_msg=c,
                    )
                    columns += 1
        rows += len(expected)
        count += 1
    except (AssertionError, KeyError, TypeError, ValueError, IndexError) as e:
        failures.append((path.name, str(kwargs), str(e)[:230]))
        print(*failures[-1], flush=True)


compare("read_tmy2", lib / "12839.tm2")
for year in (None, 1987):
    compare(
        "read_epw",
        d / "NLD_Amsterdam062400_IWEC.epw",
        str(year or ""),
        coerce_year=year,
    )
    for f in ["703165TY.csv", "723170TYA.CSV"]:
        compare("read_tmy3", lib / f, str(year or ""), coerce_year=year)
compare("read_tmy3", next(d.glob("*TMY3 format.csv")))
compare("read_tmy3", lib / "703165TY.csv", map_variables=False)
for f in sorted(d.glob("midc_*txt")):
    raw = "raw" in f.name
    compare(
        "read_midc",
        f,
        "short" if "short_header" in f.name else "raw" if raw else "",
        raw_data=raw,
    )
compare(
    "read_midc",
    d / "midc_20181014.txt",
    "rename",
    variable_map={"Global PSP [W/m^2]": "ghi"},
)
for mapped in (True, False):
    for name, pattern in (
        ("read_srml", "SRML*txt"),
        ("read_solaranywhere", "*SA format.csv"),
        ("read_nsrdb_psm4", "test_read_psm4.csv"),
        ("read_crn", "CRN*txt"),
        ("read_surfrad", "surfrad*dat"),
    ):
        for f in sorted(d.glob(pattern)):
            compare(name, f, map_variables=mapped)
    for name, pattern in [
        ("read_pvgis_hourly", "pvgis_hourly*"),
        ("read_pvgis_tmy", "tmy_45*2023.*"),
    ]:
        for f in sorted(d.glob(pattern)):
            compare(name, f, f.suffix[1:], map_variables=mapped)
for site in ("abq", "msn"):
    compare("read_solrad", d / (site + "19056.dat"), site)
for f in sorted(d.glob("cams*.csv")):
    compare("read_cams", f)
    compare(
        "read_cams", f, "integrated", integrated=True, label="left", map_variables=False
    )
daily = d / "bsrn-lr0100-pay0616.dat"
compare("read_bsrn", daily)
compare("read_bsrn", daily, "absent", logical_records=["0500"])
full = scratch / "bsrn.dat"
full.write_bytes(gzip.decompress((d / "bsrn-pay0616.dat.gz").read_bytes()))
compare("read_bsrn", full, "uv", logical_records=["0300", "0500"])
print(
    count, "tables", rows, "rows", columns, "numeric columns", len(failures), "failures"
)
if failures or count != 50:
    raise SystemExit(1)
