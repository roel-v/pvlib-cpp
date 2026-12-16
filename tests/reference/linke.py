"""UTC month and interpolation vectors from test_clearsky.py."""
import h5py
import pandas as pd
from pathlib import Path
import pvlib
from pvlib import clearsky as c, tools
from scalar_cases import counts, literal, rows, save


def emit(k,expr,v):
    rows.append(f'check("{k}", {counts[k]}, {expr}, {literal(float(v))});')
    counts[k]+=1


data=Path(pvlib.__file__).parent/'data'/'LinkeTurbidities.h5'
for lat,lon in [(32.125,-110.875),(90,-180),(-90,180),(0.,0.),(52.1,5.1)]:
    i,j=[tools._degrees_to_index(v,k) for v,k in [(lat,'latitude'),(lon,'longitude')]]
    with h5py.File(data,'r') as f:
        cell=tuple(map(int,f['LinkeTurbidity'][i,j]))
    rows.append('{')
    rows.append('Monthly cell'+literal(cell)+';')
    for k,index in [('row',i),('column',j)]:
        emit(k,f'linke_index({lat},{lon}).{k}',index)
    for year in (2014,2016):
        dates=pd.to_datetime([f'{year}-01-01',f'{year}-06-24',f'{year}-12-31',
                              f'{year}-03-01',f'{year}-02-28'],utc=True)
        for interp in [0,1]:
            values=c.lookup_linke_turbidity(dates,lat,lon,interp_turbidity=interp)
            for day,v in zip(dates.day_of_year,values):
                emit('lookup',f'lookup_linke_turbidity(cell,{year},{day},{interp})',v)
    rows.append('}')
save()
