"""pvlib-python 0.16.1 tests/test_scaling.py."""
from pvlib import scaling
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, values):
    rows.append(f'compare("{k}", {call}, {literal(tuple(map(float,values)))});')
    counts[k] += len(values)

xy = scaling.latlon_to_xy([(9.99,4.99),(10,5),(10.01,5.01)])
rows.append('auto xy=latlon_to_xy({{9.99,4.99},{10,5},{10.01,5.01}});')
for i, pos in enumerate(xy):
    emit('xy',f'xy.at({i})',pos)
for dt in (.5,1,60,300):
    if dt == 1:
        x = np.ones(10000)
        x[5002:5004] = [1.1,.9]
        rows.append('{ Series x(10000,1); x[5002]=1.1;x[5003]=.9;')
        indices = [0,1,4096,5001,5002,5003,5004,9999]
        view = 'sample'
    else:
        x = np.array([1.,1,.8,.2,.3,np.nan,.7,.5,.5,.9,1,1])
        rows.append('{ Series x='+literal(tuple(x))+';')
        indices = np.arange(len(x))
        view = ''
    y,w,t = scaling.wvm(x,xy,5,dt)
    rows.append(f'auto r=wvm(x,xy,5,{dt});')
    emit('smoothed',view+'(r.smoothed)',y[indices])
    emit('times','r.times',t)
    for i, line in enumerate(w):
        emit('wavelet',view+f'(r.wavelet.at({i}))',line[indices])
    rows.append('}')
save()
