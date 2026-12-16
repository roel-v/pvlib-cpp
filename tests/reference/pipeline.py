"""pvlib-python tests/test_modelchain.py with conftest.py parameters."""
from pvlib import pvsystem as ps, modelchain as mc, location
import pandas as pd
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1
def serialize(m):
    return '{'+','.join('{"'+k+'",'+literal(v)+'}' for k,v in m.items() if isinstance(v,(float,int,np.number)))+'}'
module = dict(Cells_in_Series=96, Isco=5.09115, Impo=4.54629, Voco=59.2608,
              Vmpo=48.3156, Aisc=.000397, Aimp=.000181, Bvoco=-.21696, Mbvoc=0.,
              Bvmpo=-.235488, Mbvmp=0., N=1.4032, IXO=4.97599, IXXO=3.18803, FD=1)
for key,vals in [('A',[.928385,.068093,-.0157738,.0016606,-6.93e-5]),
                 ('B',[1,-.002438,.0003103,-.00001246,2.11e-7,-1.36e-9]),
                 ('C',[1.01284,-.0128398,.279317,-7.24463,.996446,.003554,1.15535,-.155353])]:
    module.update({key+str(j):v for j,v in enumerate(vals)})

site=location.Location(32,-111,altitude=700)
idx=pd.date_range('2024-06-21 15:00',periods=4,freq='4h',tz='UTC')
temp=dict(a=-3.47,b=-.0594,deltaT=3)
sandia=dict(Paco=250.,Pdco=259.5220505,Vdco=40.24260317,Pso=1.771614224,
            C0=-2.48e-5,C1=-9.01e-5,C2=6.69e-4,C3=-.0189,Pnt=.02)
for key in ['pvwatts','sapm','cec']:
    m={'pvwatts':dict(pdc0=320,gamma_pdc=-.004),'sapm':module,
       'cec':dict(alpha_sc=.002,I_L_ref=9,I_o_ref=1e-10,R_sh_ref=200,R_s=.5,a_ref=1.5,
                  Adjust=2,V_mp_ref=35,I_mp_ref=9,b=.05)}[key]
    inv={'pdc0':5000} if key=='pvwatts' else sandia
    angles=[90,270] if key=='pvwatts' else [180]
    count=10 if key=='pvwatts' else 1
    arrays=[ps.Array(ps.FixedMount(30,a),module_parameters=m,temperature_model_parameters=temp,
                     modules_per_string=count,array_losses_parameters={'dc_ohmic_percent':2}) for a in angles]
    system=ps.PVSystem(arrays=arrays,inverter_parameters=inv)
    rows.append('{std::vector<Array> arrays;')
    for az in angles:
        rows.append('{ Array a(FixedMount(30,'+str(az)+'));a.module_parameters='+serialize(m)+';')
        rows.append('a.temperature_model_parameters='+serialize(temp)+';a.modules_per_string='+str(count)+';')
        rows.append('a.array_losses_parameters={{"dc_ohmic_percent",2}};arrays.push_back(a);}')
    rows.append('PVSystem s(arrays,'+serialize(inv)+');')
    if key=='cec':
        chain=mc.ModelChain(system,site,dc_ohmic_model='dc_ohms_from_percent')
        rows.append('Models opt;opt.dc_ohmic="dc_ohms_from_percent";ModelChain chain(s,site,opt);')
    else:
        chain=getattr(mc.ModelChain,'with_'+key)(system,site)
        rows.append('auto chain=ModelChain::with_'+key+'(s,site);')
    for method,weather in [('run_model',dict(ghi=[500,900,400,0],dni=[600,800,550,0],dhi=[100,120,90,0])),
        ('run_model_from_poa',dict(poa_global=[500,900,400,0],poa_direct=[400,780,310,0],
                                   poa_diffuse=[100,120,90,0],module_temperature=[28,49,32,20])),
        ('run_model_from_effective_irradiance',dict(effective_irradiance=[550,880,380,0],
                                                  cell_temperature=[25,44,35,20]))]:
        w=pd.DataFrame(weather,index=idx)
        per_array=len(arrays)>1 and method!='run_model'
        getattr(chain,method)((w,w) if per_array else w)
        rows.append('{Input data;')
        for t,v in w.iterrows():
            rows.append('data.push_back({'+str(t.timestamp())+',{'+','.join([serialize(v.to_dict())]*(2 if per_array else 1))+'}});')
        rows.append('chain.'+method+'(data);')
        r=chain.results
        for j in range(len(idx)):
            rows.append('{auto& r=chain.results.at('+str(j)+');')
            emit('ac','r.ac',r.ac.iloc[j])
            for i in range(len(arrays)):
                for k in ['effective_irradiance','cell_temperature','dc']:
                    v=getattr(r,k)
                    if isinstance(v,tuple):
                        v=v[i]
                    if isinstance(v,pd.DataFrame):
                        v=v.p_mp
                    emit(k,f'r.{k}.at({i})'+('.p_mp' if k=='dc' else ''),v.iloc[j])
            rows.append('}')
        rows.append('}')
    rows.append('}')
save()
