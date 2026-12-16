"""Shared serialization for scalar reference suites."""
from collections import Counter
import hashlib
import json
import math
from pathlib import Path
import sys

import numpy as np
import pvlib

if pvlib.__version__ != "0.16.1":
    raise RuntimeError("Review upstream changes before changing the pin")
out = Path(sys.argv[1])
out.mkdir()
rows = []
counts = Counter()


def literal(x):
    if isinstance(x, int) and -2147483647 <= x <= 2147483647:
        return str(x)
    if x is None:
        return "std::nullopt"
    if isinstance(x, str):
        return json.dumps(x)
    if isinstance(x, tuple):
        return "{" + ", ".join(map(literal, x)) + "}"
    if math.isnan(x):
        return "missing"
    if math.isinf(x):
        return "-infinity" if x < 0 else "infinity"
    return repr(float(x))


def case(fn, *args):
    with np.errstate(all="ignore"):
        expected = float(fn(*args))
    name = fn.__name__
    call = name + "(" + ", ".join(map(literal, args)) + ")"
    rows.append(f'check("{name}", {counts[name]}, {call}, {literal(expected)});')
    counts[name] += 1
    return expected


def save():
    data = ("\n".join(rows) + "\n").encode("ascii")
    (out / "cases.inc").write_bytes(data)
    manifest = f"# pvlib-python 0.16.1\ncases.inc {len(rows)} {hashlib.sha256(data).hexdigest()}\n"
    (out / "manifest.txt").write_bytes(manifest.encode("ascii"))
    print(counts, len(rows))


def fields(fn, *args, vector=False, **kwargs):
    """Emit one scalar comparison per named return value."""
    inputs = [np.array([float(x)]) if vector and x is not None else x for x in args]
    with np.errstate(all="ignore"):
        result = fn(*inputs, **kwargs)
    call = fn.__name__ + "(" + ", ".join(map(literal, args)) + ")"
    if kwargs.get("return_components"):
        call = call.replace("get_sky_diffuse(", "sky_components(")
    for field in result:
        name = fn.__name__ + "." + field
        value = np.asarray(result[field]).item()
        rows.append(f'check("{name}", {counts[name]}, {call}.{field}, {literal(value)});')
        counts[name] += 1

