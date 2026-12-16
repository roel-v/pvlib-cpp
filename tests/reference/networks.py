"""Adapted from pvlib 0.16.1 tests/iotools."""
from pathlib import Path
import io
import json
import sys
import pandas as pd
from pvlib import iotools as io_pv
from scalar_cases import counts, rows, literal, save

src = Path(sys.argv[2])


def fixture(reader, path, variables, args="", **kw):
    optional = not isinstance(path, str)
    if optional:
        filename = path.relative_to(src).as_posix()
        rows.append('if(argc==2){ std::ifstream input(root/'+json.dumps(filename)+');')
    else:
        rows.append('{ std::istringstream input('+json.dumps(path)+');')
        path = io.StringIO(path)
    name = reader.__name__
    res = reader(path, **kw)
    table, meta = (res,{}) if isinstance(res,pd.DataFrame) else res
    rows.append(f'auto tab={name}(input{args});')
    rows.append(f'require(tab.columns==Strings{literal(tuple(table.columns))});')
    rows.append(f'require(tab.utc.size()=={len(table)} && tab.rows.size()==tab.utc.size());')
    for key in ["latitude","longitude","TZ","altitude"]:
        if key in meta and isinstance(meta[key],(int,float)):
            rows.append(f'require(std::abs(number(tab.meta.at("{key}"))-({literal(meta[key])}))<1e-8);')
    for i in sorted({0,len(table)//2,len(table)-1}):
        rows.append(f'require(tab.utc.at({i})=={int(table.index[i].timestamp())}LL);')
        for col in variables:
            value = table[col].iloc[i]
            rows.append(f'check("{name}",{counts[name]},tab.numeric({i},"{col}"),{literal(value)});')
            counts[name] += 1
    rows.append('}')

from pvlib.iotools import crn
sample = [53131,20190101,1610,20190101,910,3,-111.17,32.24,-9999,0,296,0,4.4,'C',0,
          90,0,-99,-9999,24,0,.78,0]
fixture(io_pv.read_crn,' '*200+'ignored\n'+''.join(str(v).ljust(w) for v,w in zip(sample,crn.WIDTHS))+'\n',['temp_air','ghi'])
d=src/'tests/data'
for f in ['CRNS0101-05-2019-AZ_Tucson_11_W.txt','CRN_with_problems.txt']:
    fixture(io_pv.read_crn,d/f,['temp_air','ghi','wind_speed'])
fixture(io_pv.read_solrad,d/'abq19056.dat',['ghi','dni'])
fixture(io_pv.read_solrad,d/'msn19056.dat',['ghi','dni'],',true')
fixture(io_pv.read_surfrad,d/'surfrad-slv16001.dat',['ghi','temp_air'])
save()
