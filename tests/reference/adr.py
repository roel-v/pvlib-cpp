"""Adapt test_fit_pvefficiency_adr and its round trip from pvlib 0.16.1."""
import numpy as np
from pvlib import pvarray as p
from scalar_cases import counts, rows, literal, save


def emit(label,expr,v):
    rows.append(f'check("{label}", {counts[label]}, {expr}, {literal(v)});')
    counts[label]+=1


g=np.array([1000,200]*3)
t=np.array([25,25,50,50,75,75])
y=np.array([1.,.949125,.928148,.876472,.855759,.803281])
for i in range(3):
    if i:
        g=np.tile([80.,160.,300.,600.,800.,1000.,1150.],5)
        t=np.repeat([0.,15.,25.,50.,75.],7)
        y=p.pvefficiency_adr(g,t,.21,-6.8,.019,.08,.04)
        if i==2:
            y[3]+=.035
    params=p.fit_pvefficiency_adr(g,t,y)
    rows.append('{')
    rows.append('auto q=fit_pvefficiency_adr('+', '.join(literal(tuple(a)) for a in (g,t,y))+');')
    for key,v in params.items():
        emit('adr_params.'+key,'q.'+key,v)
    for a,b,v in zip(g,t,p.pvefficiency_adr(g,t,**params)):
        emit('adr_roundtrip',f'pvefficiency_adr({literal(a)},{literal(b)},q.k_a,q.k_d,q.tc_d,q.k_rs,q.k_rsh)',v)
    rows.append('}')
save()
