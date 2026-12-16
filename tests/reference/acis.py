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
    rows.append("require(last.method==\"POST\");")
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
for name in ['prism','mpe','nrcc','station_data','available_stations']:
    args=(45,8,'2024-01-01','2024-01-01')
    if name=='nrcc':
        args+=('3',)
    if name=='station_data':
        args=('TEST',)+args[2:]
    if name=='available_stations':
        args=((40,50),(5,10))
    meta=dict(ll=[8,45],elev=100)
    doc={'meta':meta,'data':[['2024-01-01',2,-999,0,1,1,2,3]]}
    if name=='station_data':
        doc['data']=[['2024-01-01','3','1','2','M','T','0','0','0','1','2']]
    if name=='mpe':
        doc['data']=[['2024-01-01',2]]
    if name=='available_stations':
        doc={'meta':[meta]}
    body=json.dumps(doc)
    with patch('requests.post',return_value=Mock(json=lambda:doc)) as mock:
        result=getattr(iotools,'get_acis_'+name)(*args)
    url=mock.call_args.args[0]
    available=name=='available_stations'
    df=result if available else result[0]
    call='get_acis_'+name+'(send,'+','.join(map(literal,args))+')'
    verify(name,call,df,body,SimpleNamespace(url=url),df.columns,not available)
    if not available:
        emit('alt','number(tab.meta.at("altitude"))',result[1]['altitude'])
        rows[-1]=rows[-1].replace('tab.meta','get_acis_'+name+'(send,'+','.join(map(literal,args))+').meta')
save()
