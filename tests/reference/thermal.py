"""Adapt test_temperature.py and test_pvsystem.py for pvlib 0.16.1."""
import numpy as np
from pvlib import temperature as t, pvsystem as p
from scalar_cases import case, counts, literal, rows, save

for g,ta,w in [(900,20,5),(1000,25,1),(1000,30,1),(0,-20,0),(np.nan,25,2),
               *[(i,10+i/100,i/100) for i in range(100,1300,100)]]:
    a,b,d = -3.47,-.0594,3
    tm=case(t.sapm_module,g,ta,w,a,b)
    case(t.sapm_cell,g,ta,w,a,b,d)
    case(t.sapm_cell_from_module,tm,g,d)
    case(t.faiman,g,ta)
    case(t.faiman_rad,g,ta,w)
    case(t.faiman_rad,g,ta,w,300.,20.,6.,.6,.9)
    case(t.ross,g,ta,50)
    case(t.ross,g,ta,None,.0375)
    case(t.noct_sam,g,ta,w,45,.2)
    case(t.generic_linear,g,ta,w,22,4,.2,.9)
for standoff in [-1,0,.001,.499,.5,1.49,1.5,2.5,3.5,3.501,4]:
    case(t.noct_sam,1000.,25.,1.,45.,.2,900.,.91,2,standoff)
for g in [0,1,100,199.99,200,200.01,900,999,1000,1001,1200,np.nan]:
    for k in [.01,.2]:
        case(p.pvwatts_dc,g,30,100,-.003,25,k,0)
        case(p.pvwatts_dc,g,30,100,-.003,25,k,1)
case(p.pvwatts_losses)
case(p.pvwatts_losses,0,1,2,3,4,5,6,7,8,9)
case(p.dc_ohmic_losses,.1425,8)
case(p.dc_ohms_from_percent,30,8,2,10,3)

for name,args in [('faiman',(25,6.84)),('pvsyst',(29,0,.16,.91)),
                  ('noct_sam',(45,.18,.89)),('sapm',(-3.47,-.0594))]:
    model=t.GenericLinearModel(.2,.9)
    getattr(model,'use_'+name)(*args)
    rows.append('{')
    rows.append('GenericLinearModel m(.2,.9);')
    rows.append('m.use_'+name+'('+', '.join(map(literal,args))+');')
    def check(key,value):
        rows.append(f'check("{key}", {counts[key]}, m.{key}, {literal(value)});')
        counts[key]+=1
    for target in ['get_generic_linear','to_faiman','to_pvsyst','to_noct_sam','to_sapm']:
        for field,v in getattr(model,target)().items():
            check(target+'().'+field,v)
    check('operator()(900,20,5)',model(900,20,5))
    check('operator()(900,20,5,.12)',model(900,20,5,.12))
    rows.append('}')
save()
