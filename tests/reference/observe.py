"""Run from the root of the pinned pvlib sdist. No remote tests."""

import json
import sys
from datetime import date, datetime
from pathlib import Path

import numpy as np
import pandas as pd
import pvlib
import pytest

assert pvlib.__version__ == "0.16.1"
out = Path(sys.argv[1])
out.mkdir()
cases = {}
calls = {}
active = None


@pytest.hookimpl(tryfirst=True)
def pytest_collection_modifyitems(items):
    for item in items:
        cases[item.nodeid] = (
            "remote" if item.get_closest_marker("remote_data") else "pending"
        )


def pytest_runtest_logreport(report):
    if report.skipped or report.failed or report.when == "call":
        cases[report.nodeid] = (
            "xfail" if hasattr(report, "wasxfail") else report.outcome
        )


def pack(x):
    if isinstance(x, (bool, int, float, str)) or x is None:
        return x
    if isinstance(x, (datetime, date, pd.DatetimeIndex)):
        ts = pd.DatetimeIndex([x]) if not isinstance(x, pd.DatetimeIndex) else x
        return {
            "utc": (ts.as_unit("ns").asi8 / 1e9).tolist(),
            "doy": ts.dayofyear.tolist(),
            "offset": (
                (ts.tz_localize(None).as_unit("ns").asi8 - ts.as_unit("ns").asi8)
                // 10**9
            ).tolist(),
        }
    if isinstance(x, np.generic):
        return pack(x.item())
    if isinstance(x, (pd.Series, pd.Index, np.ndarray)):
        if isinstance(x, pd.Series) and x.dtype.kind == "M":
            return pack(pd.DatetimeIndex(x))["utc"]
        if x.size > 20000 or x.dtype.kind not in "biuf":
            raise TypeError
        return np.asarray(x).tolist()
    if isinstance(x, pd.DataFrame):
        return pack(dict(x.items()))
    if isinstance(x, dict):
        return {str(k): pack(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [pack(v) for v in x]
    raise TypeError


def caller(frame):
    parent = frame.f_back
    while parent and parent.f_globals.get("__name__") == "pvlib._deprecation":
        parent = parent.f_back
    return parent


def scope(parent):
    if not parent:
        return None
    if "/tests/" in parent.f_code.co_filename.replace("\\", "/"):
        return ""
    if parent.f_globals.get("__name__") in (
        "pvlib.pvsystem",
        "pvlib.location",
        "pvlib.modelchain",
    ):
        return "@"
    return None


def observe(frame, event, value):
    if event != "return":
        return
    mod = frame.f_globals.get("__name__", "")
    if not isinstance(mod, str) or not mod.startswith("pvlib."):
        return
    code = frame.f_code
    if code.co_name.startswith(("_", "<")) or "<locals>" in code.co_qualname:
        return
    parent = caller(frame)
    if scope(parent) is None:
        return
    key = scope(parent) + mod + "." + code.co_qualname
    entries = calls.setdefault(active, {}).setdefault(key, [])
    if len(entries) >= 100:
        return
    # Return-time locals may have been reassigned. Read the argument snapshot.
    entry = snapshots.pop(id(frame), None)
    if entry is None:
        return
    try:
        entries.append([entry, pack(value)])
    except (TypeError, ValueError, OverflowError, RecursionError):
        pass


snapshots = {}


def profile(frame, event, arg):
    if event == "return":
        observe(frame, event, arg)
    elif event == "call":
        mod = frame.f_globals.get("__name__", "")
        if not isinstance(mod, str) or not mod.startswith("pvlib."):
            return
        parent = caller(frame)
        if scope(parent) is None:
            return
        code = frame.f_code
        args = code.co_varnames[: code.co_argcount + code.co_kwonlyargcount]
        try:
            entry = {
                k: pack(frame.f_locals[k]) for k in args if k not in ("self", "cls")
            }
            if code.co_name == "normalize_max2one":
                entry["pandas"] = isinstance(
                    frame.f_locals["a"], (pd.Series, pd.DataFrame)
                )
            if code.co_name in (
                "detect_clearsky",
                "fully_covered_nrel",
                "coverage_nrel",
                "hsu",
                "fuentes",
                "prilliman",
            ):
                first = frame.f_locals[args[0]]
                if isinstance(first, pd.Series) and isinstance(
                    first.index, pd.DatetimeIndex
                ):
                    entry["_clock"] = pack(first.index)["utc"]
            if code.co_name in ("get_solarposition", "marion_diffuse"):
                entry["_kwargs"] = pack(frame.f_locals.get("kwargs", {}))
            snapshots[id(frame)] = entry
        except (TypeError, ValueError, OverflowError, KeyError, RecursionError):
            snapshots.pop(id(frame), None)


@pytest.hookimpl(hookwrapper=True)
def pytest_runtest_call(item):
    global active
    active = item.nodeid
    old = sys.getprofile()
    try:
        sys.setprofile(profile)
        yield
    finally:
        sys.setprofile(old)
        snapshots.clear()


if __name__ == "__main__":
    status = pytest.main(
        [
            "-q",
            "-p",
            "no:cacheprovider",
            "tests",
            "-m",
            "not remote_data",
            "--disable-warnings",
        ],
        plugins=[sys.modules[__name__]],
    )
    (out / "cases.json").write_text(json.dumps(cases), encoding="utf8")
    (out / "calls.json").write_text(json.dumps(calls), encoding="utf8")
    sys.exit(status)
