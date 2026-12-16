"""pvlib-python tests/test_modelchain.py irradiance completion."""
from pvlib import pvsystem as ps, modelchain as mc, location
import pandas as pd
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1
def module(m):
    return '{'+','.join('{"'+k+'",'+literal(v)+'}' for k,v in m.items() if isinstance(v,(float,int,np.number)))+'}'

site=location.Location(32,-111,altitude=700)
a=ps.Array(ps.FixedMount(30,180),module_parameters={'pdc0':320,'gamma_pdc':-.004},
           temperature_model_parameters={'a':-3.47,'b':-.0594,'deltaT':3})
s=ps.PVSystem(arrays=[a],inverter_parameters={'pdc0':300})
chain=mc.ModelChain.with_pvwatts(s,site,clearsky_model='simplified_solis')
idx=pd.date_range('2024-06-21 17:00',periods=3,freq='4h',tz='UTC')
data=pd.DataFrame(dict(ghi=[500,900,80],dni=[500,780,200],dhi=[100,120,40]),index=idx)
for k in data:
    df=data.drop(columns=k)
    chain.complete_irradiance(df)
    rows.append('{Input input;')
    for t,v in df.iterrows():
        rows.append('input.push_back({'+str(t.timestamp())+',{'+module(v.to_dict())+'}});')
    rows.append('chain.complete_irradiance(input); if(chain.results.size()!=3)return 1;')
    for i,x in enumerate(chain.results.weather[k]):
        emit(k,f'chain.results.at({i}).weather.at(0).at("{k}")',x)
    rows.append('}')
save()
