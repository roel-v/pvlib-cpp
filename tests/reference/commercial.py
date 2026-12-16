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
            emit(name,f'tab.numeric({i},"{col}")',df[col].astype("Float64").to_numpy(dtype=float,na_value=np.nan)[i])
    rows.append('}')


def mock_get(body):
    response=Mock(status_code=200,ok=True,text=body,content=body.encode())
    response.json.side_effect=lambda:json.loads(body)
    return patch('requests.get',return_value=response)

from types import SimpleNamespace
def request(mock):
    call=mock.call_args
    return SimpleNamespace(url=call.args[0] if call.args else call.kwargs['url'],params=call.kwargs['params'])

body=json.dumps({'values':{'temperature':[21],'global_horizontal_irradiance':[670],'empty':None},
    'meta':{'lat':45,'lon':8},'start_times':['2024-01-01T10:00:00Z'],'end_times':['2024-01-01T10:15:00Z']})
for k in ["forecast_basic","forecast_precision","observation_realtime","observation_training","tmy"]:
    name='get_meteonorm_'+k
    args=(45,8,'dummy') if k=='tmy' else (45,8,'2024-01-01','2024-01-02','dummy')
    with mock_get(body) as mock:
        df,_=getattr(iotools,name)(*args)
    verify(k,name+'(send,'+','.join(map(literal,args))+')',df,body,request(mock),['ghi','temp_air'])
body=('<dataDeliveryResponse xmlns="http://geomodel.eu/schema/ws/data"><site>'
      '<metadata>#Latitude:45#Longitude:8#Elevation:250 m a.s.l.</metadata>'
      '<columns>GHI AP SA PWAT</columns><rows><row dateTime="2024-01-01T12:00:00+00:00" '
      'values="-9 980 -90 15"/></rows></site></dataDeliveryResponse>')
with patch('requests.post',return_value=Mock(ok=True,text=body)) as mock:
    df,_=iotools.get_solargis(45,8,'2024-01-01','2024-01-02',['GHI','AP','SA','PWAT'],'dummy',60)
verify('solargis','get_solargis(send,45,8,"2024-01-01","2024-01-02",{"GHI","AP","SA","PWAT"},"dummy","60")',
       df,body,SimpleNamespace(url=mock.call_args.args[0],params={}),df.columns)
body=json.dumps({'Status':'Done','WeatherDataResults':[{'Status':'Success','WeatherDataPeriods':{
    'TimeResolution_Minutes':60,'WeatherDataPeriods':[{'ObservationTime':'2024-01-01T12:00:00Z',
    'GlobalHorizontalIrradiance_WattsPerMeterSquared':600}]},'WeatherSourceInformation':{
    'Latitude':45,'Longitude':8,'Elevation_Meters':250}}]})
with mock_get(body) as mock,patch('requests.post',return_value=Mock(ok=True,json=lambda:{'WeatherRequestId':'abc'})):
    df,_=iotools.get_solaranywhere(45,8,'dummy')
verify('solaranywhere','get_solaranywhere(poll,45,8,"dummy")',df,body,
       SimpleNamespace(url=mock.call_args.args[0],params={}),['ghi'])
save()
