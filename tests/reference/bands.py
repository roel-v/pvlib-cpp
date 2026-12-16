"""pvlib-python 0.16.1 tests/spectrum/test_spectrl2.py and conftest.py."""
from pvlib.spectrum import spectrl2
import numpy as np
from scalar_cases import rows, literal, save

for inputs in [
    (47.912086486816406, 47.91208648681641, 0, .2, 101300, 1.4899535986910446,
     1.42, .344, .1, 75),
    (89.9, 100, 65, .6, 91000, 35, .9, .31, .3, 365),
    (30, 10, 20, tuple(np.linspace(.1, .6, 122)), 101325, 1.15, 3, .4, .11,
     200, .88, 1.3, .1, .7)]:
    args = list(inputs)
    if isinstance(args[3], tuple):
        args[3] = np.asarray(args[3])[:, None]
    result = spectrl2(*args)
    rows.append('{ auto bands = spectrl2(' + ','.join(map(literal, inputs)) + ');')
    for key, values in result.items():
        rows.append(f'compare("{key}", bands.{key}, {literal(tuple(values.ravel()))});')
    rows.append('offset+=122; }')
save()
