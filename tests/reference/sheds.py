"""Adapt test_ants2d and test_infinite_sheds for pvlib 0.16.1."""
import numpy as np
from pvlib.bifacial import infinite_sheds as sh, ants2d
from scalar_cases import counts, literal, rows, save


def emit(k,expr,x):
    rows.append(f'check("{k}", {counts[k]}, {expr}, {literal(float(x))});')
    counts[k]+=1


def arguments(args):
    return ', '.join(map(literal,args))


for t,z,az in [(0,0,180),(30,60,175),(60,80,150),(90,60,270),(45,89,85)]:
    for model in ['isotropic','haydavies']:
        a=(t,180,z,az,.5,1.,2.,700.,200.,1000.,.2,model,1360.,.95,.9)
        out=sh.get_irradiance(*a)
        rows.append('{')
        rows.append('auto q=infinite_sheds::get_irradiance('+arguments(a)+');')
        for k,v in out.items():
            emit(k,'q.'+k,np.asarray(v).item())
        rows.append('}')
for t,az in [(45,225),(-45,135),(0,180)]:
    for model in ['isotropic','haydavies','perez','perez-driesse']:
        tilt,slope=(5.,-4.) if model=='perez-driesse' else (0.,0.)
        a=(t,180,60,az,.5,2.5,4.,700.,200.,1000.,.2,model,1360.,2.,3,4,tilt,slope)
        out,ground=ants2d.get_irradiance(*a,return_ground_components=True)
        rows.append('{')
        rows.append('auto q=ants2d::get_irradiance('+arguments(a)+');')
        for key,d in [('rows',out),('ground',ground)]:
            for k,v in d.items():
                for j,x in enumerate(np.ravel(v)):
                    emit(k,f'q.{key}.at({j}).{k}',x)
        rows.append('}')
save()
