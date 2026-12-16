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

psm = ('Time Zone,Local Time Zone,Latitude,Longitude,Elevation,City\n'
       '-7,-7,44,-111,800,"Site, 1"\nYear,Month,Day,Hour,Minute,GHI\n'
       '2020,2,29,17,45,300\n')
fixture(io_pv.read_nsrdb_psm4,psm,['ghi'])
fixture(io_pv.read_midc,'DATE (MM/DD/YYYY),PST,X\n03/01/2022,10:31,125\n',['X'])
fixture(io_pv.read_srml,'94255\t2018\t1000\t0\n1\t1\t2\t12\n1\t2\t3\t99\n',['ghi_0'])
d=src/'tests/data'
fixture(io_pv.read_midc,d/'midc_20181014.txt',['Global PSP [W/m^2]'])
fixture(io_pv.read_midc,d/'midc_raw_20181018.txt',['Direct Normal [W/m^2]'],',{},true',raw_data=True)
fixture(io_pv.read_srml,d/'SRML-day-EUPO1801.txt',['ghi_0'])
fixture(io_pv.read_nsrdb_psm4,d/'test_read_psm4.csv',['ghi'])
fixture(io_pv.read_solaranywhere,next(d.glob('*Typical*SA format.csv')),['ghi'])
save()
