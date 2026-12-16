"""Adapt test_detect_clearsky and component tests from pvlib 0.16.1."""
from pathlib import Path
import sys
import warnings
import numpy as np
import pandas as pd
from pvlib import clearsky as c, location
from scalar_cases import rows, literal, save

data=pd.read_csv(Path(sys.argv[2])/'tests/data/detect_clearsky_data.csv',
                 index_col=0,parse_dates=True,comment='#')
data.index=data.index.tz_localize('UTC').tz_convert('Etc/GMT+7')
clear=location.Location(35.04,-106.62,altitude=1619).get_clearsky(
    data.index,linke_turbidity=2.658197).ghi


def run(y,x,step,infer,n):
    times=pd.date_range('2012-04-01',freq=f'{step}min',periods=len(x))
    with warnings.catch_warnings():
        warnings.simplefilter('ignore')
        samples,parts,alpha=c.detect_clearsky(np.asarray(y),np.asarray(x),times,
            infer_limits=infer,max_iterations=n,return_components=True)
    if not infer and n==20:
        np.testing.assert_array_equal(samples,data['Clear or not'])
    def numbers(v):
        return literal(tuple(float(z) for z in v))
    rows.append('{')
    rows.append(f'auto d=detect_clearsky({numbers(y)},{numbers(x)},{step},{int(infer)},{{}},{n});')
    rows.append(f'check("alpha", iteration++, d.alpha, {literal(alpha)});')
    rows.append(f'compare("samples",d.samples,{numbers(samples)});')
    for key,v in parts.items():
        rows.append(f'compare("{key}",d.{key},{numbers(v)});')
    rows.append('}')


run(data.GHI,clear,1,False,20)
run(data.GHI,clear*1.0448,1,False,1)
for step in [5,15,30]:
    x=np.arange(20)*5.+200
    y=x*.98
    y[10]=0
    if step==15:
        y[2]=np.nan
    run(y,x,step,True,20)
save()
