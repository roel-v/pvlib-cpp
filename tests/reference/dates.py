"""pvlib-python 0.16.1 tests/test_tools.py."""
from datetime import datetime
from zoneinfo import ZoneInfo
from types import SimpleNamespace
from pvlib import tools
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, values):
    rows.append(f'compare("{k}", {call}, {literal(tuple(map(float,values)))});')
    counts[k] += len(values)


def scalar(k,call,value):
    rows.append(f'check("{k}",{counts[k]},{call},{literal(value)});')
    counts[k]+=1


for key, name, dates in [
    ('Etc/GMT+5','west',[(1974,6,22,18,30,15),(1899,12,31,7,0,0)]),
    ('UTC','utc',[(1890,1,1,0,0,0),(2000,2,29,23,59,59)]),
    ('Europe/Amsterdam','ams',[(2024,3,31,2,30,0),(2024,10,27,2,30,0),
                               (2024,5,21,0,1,2)])]:
    for parts in dates:
        for fold in [0,1]:
            dt = datetime(*parts,fold=fold)
            aware = dt.replace(tzinfo=ZoneInfo(key))
            expected = tools.localize_to_utc(dt,SimpleNamespace(tz=key))
            args=literal(parts+(0,fold))+','+name
            scalar('spa_utc','localize_to_utc('+args+')',expected.timestamp())
            djd=tools.datetime_to_djd(aware)
            scalar('djd','datetime_to_djd('+args+')',djd)
            back=tools.djd_to_datetime(djd,key)
            for attr in ['year','month','day','hour','minute','second','fold']:
                scalar(attr,f'djd_to_datetime({djd},{name}).{attr}',getattr(back,attr))
for v in [(1,-2,4),(0,0),(np.nan,1,2),(-1,-3)]:
    with np.errstate(all='ignore'):
        emit('norm','normalize_max2one('+literal(v)+')',tools.normalize_max2one(np.array(v)))
save()
