"""Adapt test_pvsyst.py IEC 61853 Table 3 cases from pvlib 0.16.1."""
import numpy as np
from pvlib import pvsystem as ps
from pvlib.ivtools import sdm
from scalar_cases import counts, literal, rows, save

g=np.array([100,100,200,200,400,400,400,600,600,600,600,800,800,800,800,
            1000,1000,1000,1000,1100,1100,1100],float)
t=np.array([15,25,15,25,15,25,50,15,25,50,75,15,25,50,75,15,25,50,75,25,50,75],float)
for params in [(.001,1.,-.0001,10.,1e-11,300,1500,.2,60,5.5,1.121),
               (.001,1.5,.0001,1.8,1e-9,3000,10000,5.,108,5.5,1.4)]:
    iv=ps.singlediode(*ps.calcparams_pvsyst(g,t,*params))
    columns=(g,t,iv.i_sc,iv.v_oc,iv.i_mp,iv.v_mp)
    rows.append('{')
    rows.append('std::vector<OperatingPoint> data'+literal(tuple(zip(*columns)))+';')
    for opt in [(),(.0005,-.003,params[7],.15,200.)]:
        args=(params[8],params[-1],*opt)
        fitted=sdm.fit_pvsyst_iec61853_sandia_2025(*columns,*args)
        rows.append('{')
        rows.append('auto q=fit_pvsyst_iec61853_sandia_2025(data,'+', '.join(map(literal,args))+');')
        for k,v in fitted.items():
            rows.append(f'check("{k}", {counts[k]}, q.{k}, {literal(v)});')
            counts[k]+=1
        rows.append('}')
    rows.append('}')
save()
