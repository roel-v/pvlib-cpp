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

import io
import zipfile
from types import SimpleNamespace
csv=('valid_time,latitude,longitude,t2m,ssrd,tp\n'
     '2020-06-01 15:00:00,40,-80,298.15,360000,0.01\n')
buf=io.BytesIO()
with zipfile.ZipFile(buf,'w') as archive:
    archive.writestr('data.csv',csv)
def response(doc):
    return Mock(ok=True,json=lambda:doc)
with patch('requests.post',return_value=response({'jobID':'test','metadata':{}})),patch('requests.get',side_effect=[
    response({'status':'successful'}),response({'asset':{'value':{'href':'https://example.invalid/data'}}}),
    Mock(content=buf.getvalue())]):
    df,_=iotools.get_era5(40.01,-80.01,'2020-06-01','2020-06-01',['temp_air','ghi','precipitation'],'dummy')
verify('era5','get_era5(era,40.01,-80.01,"2020-06-01","2020-06-01",{"temp_air","ghi","precipitation"},"dummy")',
       df,csv,SimpleNamespace(url='https://example.invalid/data'),df.columns)
header='lat,40\nlon,-80\nundef,-999\n\nTimestamp (UTC),Data\n'
one=header+'2020-06-01 15:30:00,320\n2020-06-01 16:30:00,-999\n'
two=header+'2020-06-01 15:30:00,290\n2020-06-01 16:30:00,292\n'
with patch('requests.post',return_value=response({'access_token':'dummy'})),patch('requests.get',side_effect=[Mock(text=one),Mock(text=two)]):
    df,_=iotools.get_merra2(40.01,-80.01,'2020-06-01 15:00','2020-06-01 17:00','a','b',
                            'M2T1NXRAD.5.12.4',['SWGDN','T2M'])
rows.append('other='+literal(two)+';')
verify('merra','get_merra2(merra,40.01,-80.01,"2020-06-01T15:00:00","2020-06-01T17:00:00","dummy",{"M2T1NXRAD.5.12.4"},{"SWGDN","T2M"})',
       df,one,SimpleNamespace(url='https://api.giovanni.earthdata.nasa.gov/timeseries'),df.columns)
save()
