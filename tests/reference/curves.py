"""Adapt test_utils.py and test_sde.py from pvlib 0.16.1."""
import numpy as np
from pvlib import pvsystem as ps
from pvlib.ivtools import sde, utils
from scalar_cases import counts, literal, rows, save


def emit(k,expr,v):
    rows.append(f'check("{k}", {counts[k]}, {expr}, {literal(v)});')
    counts[k]+=1


v=(0.,1.,5.,10.,25.,25.00001,30.,28.,45.,47.,49.,51.,np.nan)
i=(7.,6.,6.,5.,4.,3.,2.7,2.5,np.nan,.5,-1.,0.,np.nan)
for d in [None,3]:
    result=utils.rectify_iv_curve(v,i,d)
    rows.append('{')
    rows.append(f'auto r=rectify_iv_curve({literal(v)},{literal(i)},{literal(d)});')
    for key,arr in zip(['voltage','current'],result):
        for j,x in enumerate(arr):
            emit(key,f'r.{key}.at({j})',x)
    rows.append('}')
v=np.round(np.arange(33)*.02-.005,3)
i=np.array([8.09403993,8.09382549,8.09361103,8.09339656,8.09318205,
            8.09296748,8.09275275,8.09253771,8.09232204,8.09210506,
            8.09188538,8.09166014,8.09142342,8.09116305,8.09085392,
            8.09044425,8.08982734,8.08878333,8.08685945,8.08312463,
            8.07566926,8.06059856,8.03005836,7.96856869,7.8469714,
            7.61489584,7.19789314,6.51138396,5.49373476,4.13267172,
            2.46021487,.52838624,-1.61055289])
for order in [4,3]:
    result=utils.astm_e1036(v,i,mp_fit_order=order)
    rows.append('{')
    rows.append(f'auto r=astm_e1036({literal(tuple(v))},{literal(tuple(i))},{{.75,1.15}},{{.75,1.15}},3,3,{order});')
    for j,x in enumerate(result.pop('mp_fit').coef):
        emit('poly',f'r.mp_fit.at({j})',x)
    for k,x in result.items():
        emit(k,'r.'+k,x)
    rows.append('}')
for p in [(8.,5e-10,.2,1000,1.61864),(7.,6e-7,.1,20.,.5)]:
    v=np.linspace(0,ps.singlediode(*p)['v_oc'],300)
    i=ps.i_from_v(v,*p)
    rows.append('{')
    rows.append(f'auto r=fit_sandia_simple({literal(tuple(v))},{literal(tuple(i))});')
    for k,x in zip(['il','i0','rs','rsh','a'],sde.fit_sandia_simple(v,i)):
        emit('sde.'+k,'r.'+k,x)
    rows.append('}')
save()
