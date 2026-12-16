"""pvlib-python tests/test_modelchain.py constructor and inference paths."""
from pvlib import pvsystem as ps, modelchain as mc, location
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1
def module(m):
    return '{'+','.join('{"'+k+'",'+literal(v)+'}' for k,v in m.items() if isinstance(v,(float,int,np.number)))+'}'

site=location.Location(32,-111,altitude=700)
for i,(dc,ac,iam,temp) in enumerate([
    ('pvwatts','pvwatts','ashrae','a b deltaT'),
    ('cec','sandia','physical','u_c u_v'),
    ('desoto','pvwatts','martin_ruiz','u0 u1'),
    ('pvsyst','pvwatts','physical','noct_installed'),
    ('sapm','sandia','sapm','noct module_efficiency')]):
    keys=set(ps._DC_MODEL_PARAMS[dc])|set(mc.iam._IAM_MODEL_PARAMS[iam])
    if dc=='sapm':
        keys.update(['A0','A1','b'])
    if dc=='pvsyst':
        keys.add('R_sh_exp')
    m=dict.fromkeys(sorted(keys),1.)
    inv=dict.fromkeys(['C0','C1','C2','pdc0'] if ac=='sandia' else ['pdc0'],1.)
    p=dict.fromkeys(temp.split(),1.)
    a=ps.Array(ps.FixedMount(),module_parameters=m,temperature_model_parameters=p)
    s=ps.PVSystem(arrays=[a,a],inverter_parameters=inv)
    chain=mc.ModelChain(s,site)
    rows.append('{Array a;a.module_parameters='+module(m)+';a.temperature_model_parameters='+module(p)+';')
    rows.append('PVSystem s({a,a},'+module(inv)+');ModelChain chain(s,site);')
    for k in ['dc','ac','aoi','temperature','spectral']:
        field=k+'_model'
        v=getattr(chain,field).__name__
        rows.append(f'check("{field}",{i},chain.{field}()=="{v}",1);')
    rows.append('round_trip(chain);')
    rows.append('}')
save()
