"""Adapt test_pvfactors.py from pvlib 0.16.1."""
import pandas as pd
from pvlib.bifacial.pvfactors import pvfactors_timeseries
from scalar_cases import counts, rows, literal, save

times=pd.date_range('2017-08-31T11:00',periods=2,freq='h')
out=pvfactors_timeseries([110.,140.],[20.,10.],[90.,90.],[10.,0.],0.,times,
                         [1000.,300.],[50.,500.],.4,1.75,2.44,.2)
for k,y in zip(('front','back','absorbed_front','absorbed_back'),out):
    for j,x in enumerate(y):
        rows.append(f'check("{k}", {j}, result.at({j}).{k}, {literal(x)});')
        counts[k]+=1
save()
