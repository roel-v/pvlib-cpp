"""Offline adapters compared against mocked pvlib-python 0.16.1 iotools."""
from unittest.mock import patch, Mock
import json
from pvlib import iotools
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1


def verify(name, call, df, body, request, cols, has_time=True):
    rows.append('{ response='+literal(body)+';auto tab='+call+';')
    rows.append('require(last.url=='+literal(request.url)+');')
    rows.append('require(tab.columns==Strings'+literal(tuple(df.columns)) + ');')
    rows.append(f'require(tab.rows.size()=={len(df)});')
    for k,v in request.params.items():
        if v is not None:
            rows.append('require(last.params.at('+literal(k)+')=='+literal(str(v))+');')
    for i in range(len(df)):
        if has_time:
            rows.append(f'require(tab.utc.at({i})=={int(df.index[i].timestamp())}LL);')
        for col in cols:
            emit(name,f'tab.numeric({i},"{col}")',df[col].iloc[i])
    rows.append('}')


def mock_get(body):
    response=Mock(status_code=200,ok=True,text=body,content=body.encode())
    response.json.side_effect=lambda:json.loads(body)
    return patch('requests.get',return_value=response)

from types import SimpleNamespace
def request(mock):
    call=mock.call_args
    return SimpleNamespace(url=call.args[0] if call.args else call.kwargs['url'],params=call.kwargs['params'])

body=('Time Zone,Local Time Zone,Latitude,Longitude,Elevation\n'
      '-7,-7,44,-111,800\nYear,Month,Day,Hour,Minute,GHI\n2020,2,29,17,45,300\n')
for kind in ["aggregated","conus","full_disc","polar","polar_tmy","tmy"]:
    name='get_nsrdb_psm4_'+kind
    year='tmy' if 'tmy' in kind else '2023'
    with mock_get(body) as mock:
        df,_=getattr(iotools,name)(44,-111,'dummy','example@example.invalid',year,
                                   parameters=['temp_air','pressure','ghi'])
    call=name+'(send,44,-111,"dummy","example@example.invalid","'+year+'",options)'
    verify(kind,call,df,body,request(mock),['ghi'])
body='ID,Year,DOY,MST,DNI\n0,2020,200,1300,550,100\n'
with mock_get(body) as mock:
    df=iotools.read_midc_raw_data_from_nrel('TEST','2020-07-18','2020-07-18')
verify('midc','read_midc_raw_data_from_nrel(send,"TEST","2020-07-18","2020-07-18")',df,body,request(mock),['DNI'])
doc={'inputs':{},'meta':{'inputs':{}},'outputs':{'months_selected':[],
    'hourly':[{'time':'20200101:0010','G(i)':45,'Int':0}],
    'tmy_hourly':[{'time(UTC)':'20120101:0000','G(h)':7},{'time(UTC)':'20150101:0100','G(h)':10}],
    'horizon_profile':[{'A':-180,'H_hor':7},{'A':0,'H_hor':12},{'A':180,'H_hor':7}]}}
body=json.dumps(doc)
with mock_get(body) as mock:
    df,_=iotools.get_pvgis_hourly(45,8,surface_azimuth=90)
verify('hourly','get_pvgis_hourly(send,45,8,90)',df,body,request(mock),['poa_global'])
with mock_get(body) as mock:
    df,_=iotools.get_pvgis_tmy(45,8,roll_utc_offset=1)
verify('tmy_roll','get_pvgis_tmy(send,45,8,{},1)',df,body,request(mock),['ghi'])
with mock_get(body):
    horizon,_=iotools.get_pvgis_horizon(45,8)
rows.append('auto h=get_pvgis_horizon(send,45,8);require(h.rows.size()==2);')
for i,(az,value) in enumerate(horizon.items()):
    emit('az',f'h.numeric({i},"horizon_azimuth")',az)
    emit('height',f'h.numeric({i},"horizon_elevation")',value)
save()
