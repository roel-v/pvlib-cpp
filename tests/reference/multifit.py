"""Adapt test_fit_desoto_sandia and exercise both multi-curve fits."""
import numpy as np
from pvlib import pvsystem as ps
from pvlib.ivtools import sdm
from scalar_cases import counts, literal, rows, save


def emit(k,expr,v):
    rows.append(f'check("{k}", {counts[k]}, {expr}, {literal(float(v))});')
    counts[k]+=1


g=np.tile(np.arange(400.,1100.,100.),4)
t=np.repeat([15.,25.,35.,45.],7)
specs=dict(cells_in_series=96,alpha_sc=.0025,beta_voc=-.19659)
for model in ['desoto','pvsyst']:
    if model=='desoto':
        p=ps.calcparams_desoto(g,t,.0025,2.3674,5.056,1.01e-10,837.51,1.004)
    else:
        p=ps.calcparams_pvsyst(g,t,.0025,1.05,.0002,5.056,1.01e-10,837.51,3000.,1.004,96)
    q=ps.singlediode(*p)
    v=np.linspace(0.,q.v_oc,300)
    i=ps.i_from_v(v,*p)
    curves=dict(ee=g,tc=t,v=v.T,i=i.T,**{k:q[k].values for k in q})
    result=getattr(sdm,'fit_'+model+'_sandia')(curves,specs)
    rows.append('{')
    rows.append('std::vector<Sweep> sweeps;')
    for j in range(len(t)):
        info=(g[j],t[j],q.i_sc[j],q.v_oc[j],q.i_mp[j],q.v_mp[j])
        params=tuple(x[j] for x in p)
        rows.append(f'sweeps.push_back(sweep({literal(info)}, {literal(params)}, {literal(i[-1,j])}));')
    rows.append(f'auto m=fit_{model}_sandia(sweeps,96,.0025,-.19659);')
    for key,v in result.items():
        name=model+'.'+key
        if np.isscalar(v):
            emit(name,'m.'+key,v)
        else:
            for j,x in enumerate(v):
                emit(name,f'm.{key}.at({j})',x)
    rows.append('}')
save()
