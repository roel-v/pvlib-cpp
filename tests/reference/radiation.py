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

from pvlib.iotools import bsrn
header = ('*U0001\n 21  6 2016  1\n*U0004\n -1 -1 -1\n 13  4\nSite\n'
          + ' '*21+'\n'+' '*16+'\n 136.815 186.944  491 06610\n -1 -1 -1\n 53 2\n')
for lr in ['0100','0300','0500']:
    header += '*U'+lr+'\n'
    specs = getattr(bsrn,'BSRN_LR'+lr+'_COL_SPECS')
    names = getattr(bsrn,'BSRN_LR'+lr+'_COLUMNS')
    for start in range(0,len(names),len(specs)):
        line = [' ']*specs[-1][1]
        for j,(a,b) in enumerate(specs):
            if names[start+j]!='empty':
                line[a:b] = str(start+j+1).rjust(b-a)
        header += ''.join(line)+'\n'
recs = ['0100','0300','0500']
fixture(io_pv.read_bsrn,header,['ghi','gri','uvb_global'],',{"0100","0300","0500"}',logical_records=recs)
cams = ('# Summarization (integration) period: 0 year 1 month 0 day 0 h 0 min 0 s\n'
        '# Observation period;GHI\n2020-02-01T00:00:00.0/2020-03-01T00:00:00.0;6960\n')
fixture(io_pv.read_cams,cams,['ghi'])
fixture(io_pv.read_cams,cams,['GHI'],',true,"left",false',integrated=True,label='left',map_variables=False)
d=src/'tests/data'
fixture(io_pv.read_bsrn,d/'bsrn-lr0100-pay0616.dat',['ghi','dni','temp_air'])
for f in sorted(d.glob('cams_*.csv')):
    fixture(io_pv.read_cams,f,['ghi_clear'])
save()
