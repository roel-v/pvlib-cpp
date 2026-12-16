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

csv = ('Latitude: 30\nLongitude: 10\nElevation: 100\nRadiation database: Synthetic\n'
       'time,Gb(i),T2m,Int\n20160101:0010,40,3.44,0.0\n')
fixture(io_pv.read_pvgis_hourly,csv,['poa_direct','temp_air'],',"csv"',pvgis_format="csv")
doc = {'inputs':{},'meta':{'inputs':{},'outputs':{}},'outputs':{'months_selected':[],
       'tmy_hourly':[{'time(UTC)':'20200101:0000','G(h)':7,'T2m':-2.5}]}}
fixture(io_pv.read_pvgis_tmy,json.dumps(doc),['ghi','temp_air'],',"json"',pvgis_format="json")
d=src/'tests/data'
for f in sorted(d.glob('pvgis_hourly*')):
    fixture(io_pv.read_pvgis_hourly,f,['temp_air','Int'],',"'+f.suffix[1:]+'"')
for ext in ['csv','json','epw']:
    fixture(io_pv.read_pvgis_tmy,d/('tmy_45.000_8.000_2005_2023.'+ext),['temp_air','ghi'],',"'+ext+'"')
save()
