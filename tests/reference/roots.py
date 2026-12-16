"""Adapt test_pvsystem and test_singlediode voltage/current cases."""
import numpy as np
from pvlib import pvsystem as ps, singlediode as sd
from scalar_cases import case, fields, counts, literal, rows, save


for args in [(7.,6e-7,.1,20.,.5),(7.,6e-7,0.,np.inf,.5),
             (7.,6e-7,.1,np.inf,.5),(6.,5e-9,.5,300.,1.6),(1.,1e-10,.3,1e4,1.4)]:
    for m in ['newton','brentq','chandrupatla','lambertw']:
        case(ps.i_from_v,7.504987519345052,*args,m)
        case(ps.v_from_i,.5,*args,m)
        fields(ps.singlediode,*args,m)
        if m=='lambertw':
            continue
        fields(ps.max_power_point,*args,0,np.inf,m)
        opt=(*args,.01,50.,0.,-5.5,3.28,m)
        case(sd.bishop88_i_from_v,4.,*opt)
        case(sd.bishop88_v_from_i,.5,*opt)
        for key,v in zip(['i','v','p'],sd.bishop88_mpp(*opt)):
            name='bishop88_mpp.'+key
            call='bishop88_mpp('+', '.join(map(literal,opt))+')'
            rows.append(f'check("{name}", {counts[name]}, {call}.{key}, {literal(v)});')
            counts[name]+=1
for m in ['newton','brentq','chandrupatla','lambertw']:
    fields(ps.singlediode,0.,1e-9,.1,500.,1.6,m)
save()
