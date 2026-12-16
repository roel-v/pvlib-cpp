"""Extract pvlib-python 0.16.1 irradiance.py coefficients (LICENSE.pvlib)."""
import ast
import inspect
from pathlib import Path
import sys
import pvlib
from pvlib import irradiance as ir

if pvlib.__version__ != "0.16.1":
    raise ValueError("Check upstream tables")
lines = ["// pvlib-python v0.16.1 irradiance.py via perez_tables.py. See LICENSE.pvlib."]


def assignment(fn, name):
    statements = ast.parse(inspect.getsource(fn)).body[0].body
    return next(s.value for s in statements if isinstance(s, ast.Assign)
                and ast.unparse(s.targets[0]) == name)


def row(values):
    return "{" + ", ".join(map(str, values)) + "}"


lines.append("constexpr PerezTable tables[] = {")
for model, matrix in ast.literal_eval(assignment(ir._get_perez_coefficients, "coeffdict")).items():
    lines.append('    {"' + model + '", {')
    lines.extend("        " + row(values) + "," for values in matrix)
    lines.append("    }},")
lines.append("};")
knots = ast.literal_eval(assignment(ir._f, "knots").args[0])
coeffs = ast.literal_eval(assignment(ir._f, "coefs").args[0])
lines.append("constexpr double knots[] = " + row(knots) + ";")
lines.append("constexpr double coefficients[][6] = {")
lines.extend("    " + row(values) + "," for values in coeffs[:len(knots)-3])
lines.append("};")
with Path(sys.argv[1]).open("x", encoding="ascii", newline="\n") as f:
    f.write("\n".join(lines)+"\n")
