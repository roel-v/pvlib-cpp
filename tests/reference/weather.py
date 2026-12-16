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
    table, meta = reader(path, **kw)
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

epw = 'LOCATION,Site,State,NL,X,01234,52.1,4.1,5.5,4\n'+'header\n'*7
for hour in (1,12,24):
    epw += f'2001,3,1,{hour},60,info,'+','.join(map(str,range(29)))+'\n'
fixture(io_pv.read_epw,epw,['temp_air','ghi'],',2020',coerce_year=2020)
tmy = ('123,Site,AA,-7,44,12,200\nDate (MM/DD/YYYY),Time (HH:MM),GHI (W/m^2)\n'
       '02/28/2020,24:00,0\n03/01/2020,12:30,500\n12/31/2020,24:00,0\n')
fixture(io_pv.read_tmy3,tmy,['ghi'],',2021',coerce_year=2021)
fixture(io_pv.read_epw,src/'tests/data/NLD_Amsterdam062400_IWEC.epw',['temp_air','ghi'])
fixture(io_pv.read_tmy2,src/'pvlib/data/12839.tm2',['GHI','DryBulb'])
for f in ['703165TY.csv','723170TYA.CSV']:
    fixture(io_pv.read_tmy3,src/'pvlib/data'/f,['ghi','temp_air'])
save()
