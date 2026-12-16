"""Adapted from pvlib tests/test_snow.py and test_soiling.py."""
from pvlib import snow, soiling
import pandas as pd
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, values):
    rows.append(f'compare("{k}", {call}, {literal(tuple(map(float,values)))});')
    counts[k] += len(values)


for hours in [[0, 1, 2, 3, 4, 5, 6], [0, .5, 1, 2, 4, 5, 6]]:
    t = np.array(hours)*3600
    idx = pd.to_datetime(t, unit='s')
    fall = pd.Series([1, 5, .6, 4, .23, -5, 19], idx)
    depth = pd.Series([0., 1, 6, 6.6, 10.6, 10., -2], idx)
    poa = pd.Series([400, 200, 100, 1234, 134, 982, 100], idx)
    temp = pd.Series([10, 2, 10, 1234, -4, 982, 10], idx)
    rows.append('{ Series t='+literal(tuple(t))+';')
    for k,v in zip(['f','d','p','a'], [fall,depth,poa,temp]):
        rows.append(f'Series {k}='+literal(tuple(v))+';')
    emit('full','fully_covered_nrel(t,f)', snow.fully_covered_nrel(fall))
    emit('full','fully_covered_nrel(t,f,d,1,0)', snow.fully_covered_nrel(fall,depth,1,0))
    for arg, d in [('d',depth),('{}',None)]:
        v = snow.coverage_nrel(fall,poa,temp,45,d,.8)
        rows.append('{ auto v=coverage_nrel(t,f,p,a,{45},'+arg+',.8);')
        emit('coverage','v',v)
        emit('dc','dc_loss_nrel(v,3)',snow.dc_loss_nrel(v,3))
        rows.append('}')
    rows.append('}')
a = [[10, 20, 0, 70], [1, 5, 0, 3], 40, 90, -4, 60000, 2, .4, .8, 35, .9]
emit('townsend','loss_townsend({10,20,0,70},{1,5,0,3},40,{90},{-4},{60000},2,.4,.8,35,.9)',
     snow.loss_townsend(np.array(a[0]),np.array(a[1]),*a[2:]))
for step in [3600, 86400]:
    t = np.arange(24)*step
    rain = pd.Series([0,0,.2,.3,0,0,6,0,7]+[0]*15,index=pd.to_datetime(t,unit='s'))
    rows.append('{ Series t='+literal(tuple(t))+',rain='+literal(tuple(rain))+';')
    emit('hsu','hsu(t,rain,.5,{0},{.01},{.02})',soiling.hsu(rain,.5,0,.01,.02))
    emit('hsu','hsu(t,rain,.5,{30},{.02},{.01},.001,.005,10800)',
         soiling.hsu(rain,.5,30,.02,.01,{'2_5':.001,'10':.005},pd.Timedelta('3h')))
    emit('kimber','kimber(t,rain)',soiling.kimber(rain))
    emit('kimber','kimber(t,rain,6,.05,1,.2,{t[14]},.1,3)',
         soiling.kimber(rain,6,.05,1,.2,[rain.index[14]],.1,3))
    rows.append('}')
save()
