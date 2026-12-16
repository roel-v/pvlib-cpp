"""Adapt test_pvarray.py and test_pvsystem.py from pvlib 0.16.1."""
import numpy as np
import pandas as pd
from pvlib import pvarray as pv, pvsystem as ps, spectrum
from scalar_cases import case, counts, fields, literal, rows, save

# tests/conftest.py sapm_module_params, numerical inputs only.
module = dict(Cells_in_Series=96, Isco=5.09115, Impo=4.54629, Voco=59.2608,
              Vmpo=48.3156, Aisc=.000397, Aimp=.000181, Bvoco=-.21696, Mbvoc=0.,
              Bvmpo=-.235488, Mbvmp=0., N=1.4032, IXO=4.97599, IXXO=3.18803, FD=1)
for key,vals in [('A',[.928385,.068093,-.0157738,.0016606,-6.93e-5]),
                 ('B',[1,-.002438,.0003103,-.00001246,2.11e-7,-1.36e-9]),
                 ('C',[1.01284,-.0128398,.279317,-7.24463,.996446,.003554,1.15535,-.155353])]:
    module.update({key+str(j):v for j,v in enumerate(vals)})
rows.append('const Module m'+literal(tuple(module.items()))+';')


def emit(name,expr,value):
    rows.append(f'check("{name}", {counts[name]}, {expr}, {literal(float(value))});')
    counts[name]+=1


def huld(g,t,p,type_,version):
    return pv.huld(g,t,p,cell_type=type_,k_version=version)


for g,t in [(1000,25),(200,25),(1000,50),(200,50),(1000,75),(200,75),(0,25),
            (np.nan,25),(500,20),(1200,20),(500,50),(1200,50),(1000,np.nan),
            (-1000,10),(500,25),(1100,50),(800,35)]:
    case(pv.pvefficiency_adr,g,t,1.,-6.651460,.018736,.070679,.054170)
    fields(pv.batzelis,g,t,42.57,15.27,50.26,15.98,.007351,-.120624)
    for version in ['pvgis5','PVGIS6']:
        for cell in ['cSi','cis','CdTe']:
            case(huld,g,t,100,cell,version)
    case(pv.huld,g,t,100,(1,2,3,4,5,6))
    with np.errstate(all='ignore'):
        data=ps.sapm(g,t,module)
    scaled=ps.scale_voltage_current_power(pd.DataFrame([data]),10,3).iloc[0]
    expr=f'sapm({literal(g)},{literal(t)},m)'
    for key in data:
        emit('sapm.'+key,expr+'.'+key,data[key])
        emit('scale.'+key,f'scale_voltage_current_power({expr},10,3).'+key,scaled[key])
for am in [0,1.5,4,10,20,np.nan]:
    emit('f1',f'pvlib::spectrum::spectral_factor_sapm({literal(am)},m)',
         spectrum.spectral_factor_sapm(am,module))
    for angle in [-10,0,45,90]:
        emit('effective',f'sapm_effective_irradiance(900,100,{literal(am)},{angle},m)',
             ps.sapm_effective_irradiance(900,100,am,angle,module))
save()
