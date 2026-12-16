"""Extract DIRINT coefficients from pvlib 0.16.1 irradiance.py (LICENSE.pvlib)."""
from pathlib import Path
import sys
import pvlib

assert pvlib.__version__ == '0.16.1'
a = pvlib.irradiance._get_dirint_coeffs()
assert a.shape == (6, 6, 7, 5)
with Path(sys.argv[1]).open('x', encoding='ascii', newline='\n') as f:
    print('// pvlib-python 0.16.1 via dirint_tables.py. See LICENSE.pvlib.', file=f)
    print('constexpr double coeffs[] = {', file=f)
    for row in a.reshape(-1,5):
        print('    '+', '.join(map(str,row))+',', file=f)
    print('};', file=f)
