"""pvlib-python tests/test_spa.py batch paths."""
from pvlib import spa
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1

times=np.array([0.,1066419030.,1710915600.])
for mode in ['position','sst','esd']:
    for delta in [np.array([67.]),np.array([42.,67.,75.])]:
        result=spa.solar_position_numpy(times,32.,-111.,700.,930.,12.,delta,.5667,1,
                                       sst=mode=='sst',esd=mode=='esd')
        rows.append('{auto batch=solar_position_loop('+literal(tuple(times))+','+literal(tuple(delta))+
                    ',32,-111,700,930,12,.5667,BatchMode::'+mode+');')
        for i,line in enumerate(result):
            for j,x in enumerate(line):
                emit(mode,f'batch.at({i}).at({j})',x)
        rows.append('}')
for t in [-.1,0.,.1]:
    emit('sum',f'sum_mult_cos_add_mult({{{{1,2,3}},{{4,5,6}}}},{t})',
         spa.sum_mult_cos_add_mult(np.array([[1.,2.,3.],[4.,5.,6.]]),t))
save()
