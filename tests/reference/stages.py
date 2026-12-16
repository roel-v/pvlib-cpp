"""Direct stage tests for the inventory audit. See tests/test_modelchain.py."""
from pvlib import pvsystem as ps, modelchain as mc, location, spa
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
temp=dict(a=-3.47,b=-.0594,deltaT=3)
module.update(theta_ref=[0,45,90],iam_ref=[1,.98,0])
inv=dict(Pacmax=2110.,Pnom=2200.,Vnom=396.,Vmin=155.,Vmax=413.,Vdcmax=500.,
         MPPTHi=450.,MPPTLow=150.,Pnt=.25,
         ADRCoefficients=[.01385,.0152,.00794,.00286,-.01872,-.01305,0.,0.,0.])
a=ps.Array(ps.FixedMount(30,180),module_parameters=module,temperature_model_parameters=temp,
           modules_per_string=8)
s=ps.PVSystem(arrays=[a],inverter_parameters=inv)
chain=mc.ModelChain(s,site)
rows.append('Array a(FixedMount(30,180));a.module_parameters='+serialize(module)+';')
rows.append('a.temperature_model_parameters='+serialize(temp)+';a.modules_per_string=8;')
rows.append('a.theta_ref={0,45,90};a.iam_ref={1,.98,0};')
rows.append('PVSystem s({a},'+serialize(inv)+');s.inverter_parameters["ADRCoefficients"]=1;')
rows.append('s.adr_coefficients='+literal(tuple(inv['ADRCoefficients']))+';')
rows.append('ModelChain chain(s,site);')
emit('arrays','s.num_arrays()',s.num_arrays)
emit('spectral','s.sapm_spectral_loss(2).at(0)',s.sapm_spectral_loss(2))
emit('effective','s.sapm_effective_irradiance({500},{120},2,{40}).at(0)',
     s.sapm_effective_irradiance(500,120,2,40))
emit('current','s.i_from_v(30,{9,1e-10,.5,200,1.5})',s.i_from_v(30,9,1e-10,.5,200,1.5))
for mount,expr in [(a.mount,'fixed'),(ps.SingleAxisTrackerMount(),'tracker')]:
    orientation=mount.get_orientation(60,130)
    for k in ['surface_tilt','surface_azimuth']:
        emit(k,expr+'.get_orientation(60,130).'+k,orientation[k])
idx=pd.DatetimeIndex(['2024-06-21T19:00:00Z'])
w=pd.DataFrame(dict(poa_global=[800],poa_direct=[700],poa_diffuse=[100]),index=idx)
chain.prepare_inputs_from_poa(w)
rows.append('chain.prepare_inputs_from_poa({{1718996400.,{{{"poa_global",800},{"poa_direct",700},{"poa_diffuse",100}}}}});')
for k in ['no_aoi_loss','interp_aoi_loss','schlick_aoi_loss']:
    getattr(chain,k)()
    v=np.asarray(chain.results.aoi_modifier).item()
    emit('optical','chain.'+k+'().results.at(0).aoi_modifier.at(0)',v)
chain.sapm_spectral_loss()
chain.effective_irradiance_model()
chain.sapm_temp()
chain.sapm()
chain.adr_inverter()
rows.append('chain.sapm_spectral_loss().effective_irradiance_model().sapm_temp().sapm().no_dc_ohmic_loss().no_extra_losses().adr_inverter();')
emit('ac','chain.results.at(0).ac',chain.results.ac.iloc[0])
emit('radius','pvlib::spa::earthsun_distance(0,67)',spa.earthsun_distance(np.array([0.]),67,1))
save()
