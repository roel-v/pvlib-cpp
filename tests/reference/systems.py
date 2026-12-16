"""pvlib-python 0.16.1 tests/test_pvsystem.py."""
from pvlib import pvsystem as ps
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1
def module(m):
    return '{'+','.join('{"'+k+'",'+literal(v)+'}' for k,v in m.items() if isinstance(v,(float,int,np.number)))+'}'

m=dict(pdc0=320,gamma_pdc=-.004,alpha_sc=.002,I_L_ref=9,I_o_ref=1e-10,
       R_sh_ref=200,R_s=.5,a_ref=1.5,Adjust=2,gamma_ref=1.1,mu_gamma=.001,
       R_sh_0=1000,cells_in_series=60,Technology='Mono-c-Si')
inputs=[ps.Array(ps.FixedMount(30,a),module_parameters=m,strings=i+1,modules_per_string=10)
        for i,a in enumerate((90,270))]
s=ps.PVSystem(arrays=inputs,inverter_parameters={'pdc0':5000})
rows.append('Array a(FixedMount(30,90)),b(FixedMount(30,270));')
rows.append('a.module_parameters=b.module_parameters='+module(m)+';')
rows.append('a.cell_type=b.cell_type="monosi";a.modules_per_string=b.modules_per_string=10;b.strings=2;')
rows.append('PVSystem s({a,b},{{"pdc0",5000}});')
emit('loss','s.pvwatts_losses()',s.pvwatts_losses())
emit('ac','s.get_ac("pvwatts",{1500,2000})',s.get_ac("pvwatts",(1500,2000)))
for f,args,call in [('get_aoi',(50,120),'50,120'),('get_iam',((60,30),),'{60,30}'),
                    ('first_solar_spectral_loss',(2,1.5),'{2},1.5'),
                    ('pvwatts_dc',((800,600),(30,40)),'{800,600},{30,40}'),
                    ('get_cell_temperature',((800,600),25,2,'pvsyst'),'{800,600},{25},{2},"pvsyst"')]:
    for i,x in enumerate(getattr(s,f)(*args)):
        emit(f,f's.{f}({call}).at({i})',x)
for f in ['calcparams_cec','calcparams_desoto','calcparams_pvsyst']:
    rows.append('{auto d=s.'+f+'({800,600},{30,40});')
    for i,params in enumerate(getattr(s,f)((800,600),(30,40))):
        for k,x in zip(['il','i0','rs','rsh','a'],params):
            emit(f,f'd.at({i}).{k}',x)
        emit('power',f's.singlediode(d.at({i})).p_mp',ps.singlediode(*params)['p_mp'])
    rows.append('}')
save()
