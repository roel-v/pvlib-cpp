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

import pandas as pd
from pvlib.iotools import solrad,surfrad,srml
for name,mod,station in [('solrad',solrad,'ABQ'),('surfrad',surfrad,'SLV'),('srml',srml,'EU')]:
    with patch.object(mod,'read_'+name,return_value=pd.DataFrame() if name=='srml' else (pd.DataFrame(),{})):
        _,meta=getattr(mod,'get_'+name)(station,'2024-02-28','2024-03-01')
    rows.append('{ recorded.clear();try{get_'+name+'(absent,"'+station+'","2024-02-28","2024-03-01");return 1;}catch(const std::invalid_argument&){}')
    rows.append(f'require(recorded.size()=={len(meta["filenames"])});')
    for i,filename in enumerate(meta['filenames']):
        rows.append(f'require(recorded.at({i}).find("{filename}")!=std::string::npos);')
    rows.append('}')
body=json.dumps({'properties':{'parameter':{k:dict(zip(['2025020200','2025020201'],v))
    for k,v in {'ALLSKY_SFC_SW_DWN':[50.25,-999],'PS':[98,101],'TQV':[10,25]}.items()}},
    'header':{'fill_value':-999},'parameters':{},'times':{},'geometry':{'coordinates':[8,45,250]}})
with mock_get(body) as mock:
    df,_=iotools.get_nasa_power(45,8,'2025-02-02','2025-02-02',['ghi','pressure','precipitable_water'])
verify('nasa','get_nasa_power(send,45,8,"2025-02-02","2025-02-02",{"ghi","pressure","precipitable_water"})',
       df,body,request(mock),['ghi','pressure','precipitable_water'])
save()
