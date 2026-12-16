"""Extract numerical coefficients from pvlib-python 0.16.1."""
import sys
import pvlib
from pvlib.spectrum.spectrl2 import _SPECTRL2_COEFFS

assert pvlib.__version__ == "0.16.1"
with open(sys.argv[1], 'x', newline='\n') as out:
    for row in _SPECTRL2_COEFFS:
        print('{' + ', '.join(str(float(x)) for x in row) + '},', file=out)
