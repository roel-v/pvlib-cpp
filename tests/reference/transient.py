"""Adapt transient temperature and loss cases from pvlib 0.16.1."""
import numpy as np
import pandas as pd
import warnings
from pvlib import temperature as t, pvsystem as ps
from scalar_cases import counts, rows, literal, save


def sequence(name,args,out):
    rows.append('{')
    rows.append('auto values='+name+'('+', '.join(map(literal,args))+');')
    for j,x in enumerate(out):
        rows.append(f'check("{name}", {counts[name]}, values.at({j}), {literal(x)});')
        counts[name]+=1
    rows.append('}')


for minutes in [1,5,7,20,30]:
    a=(0.,1.,3.,6.,10.,np.nan if minutes==1 else 15.,21.,27.)
    w=(0.,1.,2.,3.,2.,1.,2.,np.nan if minutes==1 else 3.)
    idx=pd.date_range('2019-01-01',freq=f'{minutes}min',periods=8)
    with warnings.catch_warnings():
        warnings.simplefilter('ignore')
        sequence('prilliman',(a,w,minutes),t.prilliman(pd.Series(a,idx),pd.Series(w,idx)))
for step,noct in [(3600,45),(300,49),(60,42)]:
    data=tuple((step*i,1000,20,1) for i in range(3))
    if step!=3600:
        data=tuple((step*i+(31 if i>5 else 0),max(0.,900*np.sin(i*.25)),15+i,i%6)
                   for i in range(18))
    idx=pd.to_datetime([x[0] for x in data],unit='s',utc=True)
    inputs=[pd.Series(col,idx) for col in list(zip(*data))[1:]]
    sequence('fuentes',(data,noct),t.fuentes(*inputs,noct))
ticks=tuple(range(-1,11))
series=(((0,.1),(5,.1),(10,.2)),((0,.05),(10,.05)),((0,.02),(4,np.nan),(9,.02)))
losses=[pd.Series(dict(s)) for s in series]
for mode in ['ffill','bfill','nearest',None]:
    out=ps.combine_loss_factors(pd.Index(ticks),*losses,fill_method=mode)
    sequence('combine_loss_factors',(ticks,series,mode or 'exact'),out)
save()
