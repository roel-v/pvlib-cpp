"""Adapt test_irradiance.py inverse and DIRINT cases from pvlib 0.16.1."""
import warnings
import pandas as pd
import numpy as np
from pvlib import irradiance as ir
from scalar_cases import counts, literal, rows, save


def emit(name, expr, value):
    rows.append(f'check("{name}", {counts[name]}, {expr}, {literal(float(value))});')
    counts[name] += 1


def args(values):
    return ", ".join(map(literal, values))


for z, az, poa in [(80,90,20),(45,135,300),(20,180,1000),(10,100,0),
                   (75,180,-5),(70,90,np.nan),(89,150,5000),(40,165,490)]:
    for tail in [(), (2., .1, 1e-12)]:
        a = (30,180,z,az,poa,1366.1,*tail)
        result = ir.ghi_from_poa_driesse_2024(*a, full_output=True)
        for key, v in zip(('ghi','converged','iterations'),result):
            emit(key, f'ghi_from_poa_driesse_2024({args(a)}).{key}', v.item())

for ghi, zen, pressure, dew in [
        ([1038.62,254.53],[10.567,72.469],[93193.]*2,None),
        ([np.nan]+[1038.62]*4,[10.567,np.nan]+[10.567]*3,
         [93193.,93193.,np.nan,93193.,93193.],[10,10,10,np.nan,10]),
        ([200.],[40.],[101325.],None),
        (np.arange(40)**2,np.linspace(95,0,40),[99000.]*40,np.linspace(-12,33,40))]:
    t = pd.date_range('2014-06-24T12:00-07:00', periods=len(ghi), freq='6h')
    g,z,p = [pd.Series(x,t) for x in (ghi,zen,pressure)]
    d = None if dew is None else pd.Series(dew,t)
    for delta in (True,False):
        for fn, a in [(ir.dirint,(g,z,t)), (ir.dirindex,(g,g*1.1,g*.9,z,t))]:
            rows.append('{')
            inputs = tuple((day,x,y,q,None if d is None else d.iloc[i],x*1.1,x*.9)
                           for i,(day,x,y,q) in enumerate(zip(t.tz_convert("UTC").day_of_year,g,z,p)))
            rows.append(f'auto v = {fn.__name__}({literal(inputs)}, {str(delta).lower()});')
            for i,value in enumerate(fn(*a,p,delta,d)):
                emit(fn.__name__,f'v.at({i})',value)
            rows.append('}')

for pressure,albedo,back,n in [(101325,.25,True,30),(93193,.25,True,30),
                              (101325,.05,True,30),(101325,.25,False,30),
                              (101325,.25,True,1),(98000,.22,True,40)]:
    seq = [(20,100,80,90),(300,70,45,135),(1000,10,20,180)]
    if n==40:
        seq += [(200,74,50,245),(90,95,82,265),(0,110,93,285),(10,110,80,95)]
    t = pd.date_range('2014-06-24T06:00-07:00', periods=len(seq), freq='3h')
    with warnings.catch_warnings():
        warnings.simplefilter('ignore', RuntimeWarning)
        out = ir.gti_dirint(*(pd.Series(col,t) for col in np.array(seq).T),t,30,180,pressure,albedo=albedo,
                            calculate_gt_90=back,max_iterations=n)
    rows.append('{')
    data = tuple((int(i.strftime('%Y%m%d')),int(i.tz_convert("UTC").day_of_year),*s,pressure,None,albedo)
                 for i,s in zip(t,seq))
    rows.append(f'auto v = gti_dirint({literal(data)},30,180,true,{str(back).lower()},{n});')
    for key in out:
        for i,value in enumerate(out[key]):
            emit("gti."+key,f'v.at({i}).{key}',value)
    rows.append('}')
save()
