"""pvlib-python tests/test_pvsystem.py array methods."""
from pvlib import pvsystem as ps
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1

for i,mount in enumerate([ps.FixedMount(30,180),ps.SingleAxisTrackerMount(axis_azimuth=180)]):
    arr=ps.Array(mount, module_parameters={'b':.04,'a_r':.15,'Vmpo':35,'Impo':9},
                 modules_per_string=12,strings=3,array_losses_parameters={'dc_ohmic_percent':2})
    kind='SingleAxisTrackerMount(0,180)' if i else 'FixedMount(30,180)'
    rows.append('{Array a('+kind+');a.module_parameters={{"b",.04},{"a_r",.15},{"Vmpo",35},{"Impo",9}};')
    rows.append('a.modules_per_string=12;a.strings=3;a.array_losses_parameters={{"dc_ohmic_percent",2}};')
    emit('resistance','a.dc_ohms_from_percent()',arr.dc_ohms_from_percent())
    for z,az in [(20,180),(70,90),(89,270)]:
        emit('aoi',f'a.get_aoi({z},{az})',arr.get_aoi(z,az))
        poa=arr.get_irradiance(z,az,700,600,100)
        for k,v in poa.items():
            emit(k,f'a.get_irradiance({z},{az},700,600,100).{k}',v)
    for model in ['ashrae','martin_ruiz','physical','schlick']:
        emit('iam',f'a.get_iam(70,"{model}")',arr.get_iam(70,model))
    for model, arg in [('schlick_diffuse',None),('martin_ruiz_diffuse',None),('marion_diffuse','ashrae')]:
        result=arr.get_iam_diffuse(30,model,arg)
        rows.append('{auto d=a.get_iam_diffuse(30,"'+model+'","'+(arg or '')+'");')
        for k,v in result.items():
            emit(k,'d.'+k,v)
        rows.append('}')
    for model in ['pvsyst','faiman','faiman_rad']:
        emit('cell',f'a.get_cell_temperature(800,20,2,"{model}")',arr.get_cell_temperature(800,20,2,model))
    rows.append('}')
save()
