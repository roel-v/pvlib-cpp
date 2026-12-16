"""Adapt test_pvsystem.py, test_singlediode.py and conftest.py for 0.16.1."""
import numpy as np
from pvlib import pvsystem as ps, singlediode as sd
from scalar_cases import counts, rows, literal, case, fields, save


def outputs(fn,args,keys,**kw):
    with np.errstate(all='ignore'):
        result=fn(*args,**kw)
    call=fn.__name__+'('+', '.join(map(literal,args))+')'
    for k,v in zip(keys,result,strict=True):
        label=fn.__name__+'.'+k
        rows.append(f'check("{label}", {counts[label]}, {call}.{k}, {literal(v)});')
        counts[label]+=1


params=['il','i0','rs','rsh','a']
for g,t in [(800,25),(0,25),(10,-20),(1000,25),(1200,75),(np.nan,20),(200,np.nan)]:
    args=(np.float64(g),t,.003,.473,7.545,1.94e-9,15.72,.094)
    outputs(ps.calcparams_desoto,args,params)
    outputs(ps.calcparams_cec,(*args,10.6),params)
    outputs(ps.calcparams_pvsyst,(g,t,.001,1.05,.001,6.,5e-9,300,1000,.5,60),params)
for il in [0.,1.,6.,10.,np.nan]:
    args=(il,5e-9,.5,300,1.6)
    fields(sd.batzelis,*args)
    case(sd.estimate_voc,il,5e-9,1.6)
    for v in [-4.,0.,12.,32.]:
        for opt in [(),(.2,45.,.002,-5.5,3.28)]:
            outputs(sd.bishop88,(v,*args,*opt),['i','v','p','di','dv','didv','dpdv','d2p'],gradients=True)
save()
