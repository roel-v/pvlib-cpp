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
body=json.dumps({'estimated_actuals':[dict(dni=836,ghi=561,azimuth=110,surface_pressure=960,
    period_end='2023-09-18T05:00:00.0000000Z',period='PT30M')]})
for k in ['live','forecast','historic','tmy']:
    fn=getattr(iotools,'get_solcast_'+k)
    for mapped in [True,False]:
        with mock_get(body) as mock:
            args=dict(start='2023-09-17') if k=='historic' else {}
            df,_=fn(-33.856784,151.215297,api_key='dummy',map_variables=mapped,**args)
        req=SimpleNamespace(url=mock.call_args.kwargs['url'])
        call=fn.__name__+'(send,-33.856784,151.215297,"dummy",'+str(int(mapped))+','
        call+=('{{"start","2023-09-17"}}' if args else '{}')+')'
        verify(k,call,df,body,req,['dni','solar_azimuth','pressure'] if mapped else ['ghi'],mapped)
        rows.append('require(last.headers.at("Authorization")=="Bearer dummy");')
body=('# Summarization (integration) period: 0 year 1 month 0 day 0 h 0 min 0 s\n'
      '# Observation period;GHI\n2020-02-01T00:00:00.0/2020-03-01T00:00:00.0;6960\n')
with mock_get(body) as mock:
    df,_=iotools.get_cams(55.7906,12.5251,'2020-01-01','2020-05-04','test@example.invalid',
                          altitude=80,time_step='1M')
req=SimpleNamespace(url=mock.call_args.args[0])
verify('cams','get_cams(send,55.7906,12.5251,"2020-01-01","2020-05-04","test@example.invalid","mcclear",80,"1M")',df,body,req,['ghi'])
save()
