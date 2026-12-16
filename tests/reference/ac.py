"""Adapt test_inverter.py, test_transformer.py and conftest.py from pvlib 0.16.1."""
import sys
from pathlib import Path
import numpy as np
import pandas as pd
from pvlib import inverter as inv, transformer
from scalar_cases import case, counts, literal, rows, save

s=dict(Paco=250.,Pdco=259.5220505,Vdco=40.24260317,Pso=1.771614224,
       C0=-2.48e-5,C1=-9.01e-5,C2=6.69e-4,C3=-.0189,Pnt=.02)
a=dict(Pacmax=2110.,Pnom=2200.,Vnom=396.,Vmin=155.,Vmax=413.,Vdcmax=500.,
       MPPTHi=450.,MPPTLow=150.,Pnt=.25,
       ADRCoefficients=(.01385,.0152,.00794,.00286,-.01872,-.01305,0.,0.,0.))
rows.append('const Sandia s'+literal(tuple(s.values()))+';')
rows.append('const Adr a'+literal(tuple(a.values()))+';')


def emit(name,expr,v):
    rows.append(f'check("{name}", {counts[name]}, {expr}, {literal(v)});')
    counts[name]+=1


for v,p in [(135,135),(154,1232),(390,1170),(420,420),(551,551),(0,0),
            (139.5,50),(550,2500),(140,0),(400,np.nan),(np.nan,20)]:
    for tol in [.1,0.,.2]:
        emit('adr',f'adr({literal(v)},{literal(p)},a,{tol})',inv.adr(np.float64(v),np.float64(p),a,tol))
for v,p in [(0,0),(25,137.5),(50,550),(40,s['Pso']),(40,-1),(40,np.nan),
            *[(42,i) for i in range(0,320,10)]]:
    emit('sandia',f'sandia({v},{literal(p)},s)',inv.sandia(v,p,s))
    result=inv.sandia_multi((v,35.),(np.float64(p),np.float64(p)*.5),s)
    emit('sandia_multi',f'sandia_multi({{{v},35}},{{{literal(p)},{literal(p*.5)}}},s)',result)
    case(inv.pvwatts,p,250)
    case(inv.pvwatts_multi,(p,p*.5),250,.95)
for power in [-800.,436016.609823837,1511820.16603752,1580687.44677249,1616441.79660171,0.,5500.]:
    for load in [0.,.007]:
        case(transformer.simple_efficiency,power,.002,load,2750000)
for label,rating in [('meas',333000.),('sim',1000.)]:
    data=pd.read_csv(Path(sys.argv[2])/'tests'/'data'/f'inverter_fit_snl_{label}.csv')
    dc=data.ac_power/data.efficiency
    result=inv.fit_sandia(data.ac_power,dc,data.dc_voltage,data.dc_voltage_level,rating,1.)
    inputs=tuple(zip(data.ac_power,dc,data.dc_voltage,data.dc_voltage_level))
    rows.append('{')
    rows.append(f'auto fit=fit_sandia({literal(inputs)},{rating},1);')
    for key,v in result.items():
        emit('fit_sandia.'+key,'fit.'+key,v)
    for fraction in (.1, .5, .9):
        voltage = result['Vdco']
        power = rating * fraction
        emit('fit_sandia.prediction', f'sandia({voltage},{power},fit)',
             inv.sandia(voltage, power, result))
    rows.append('}')
save()
