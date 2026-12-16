"""Adapt test_iam.py fitting and conversion cases from pvlib 0.16.1."""
import numpy as np
from pvlib import iam
from scalar_cases import counts, literal, rows, save


def emit(label, args, result):
    expr = label + '(' + ', '.join(map(literal, args)) + ')'
    for k,v in result.items():
        name = label+'.'+k
        rows.append(f'check("{name}", {counts[name]}, {expr}.{k}, {literal(v)});')
        counts[name] += 1


def custom(a):
    return 2*a


for source,params in [('physical',dict(n=1.5,K=4.5,L=.004)),('ashrae',dict(b=.15)),
                      ('martin_ruiz',dict(a_r=.15)),('martin_ruiz',dict(a_r=.25))]:
    for target in ['ashrae','martin_ruiz','physical']:
        if source==target=='physical':
            continue
        options = [(1,1e-7 if source==target else 1e-4,0)]
        if source=='ashrae' and target=='physical':
            options += [(0,1e-4,0),(1,1e-8,0)]
        if source=='physical' and target=='martin_ruiz':
            options += [(1,1e-4,1)]
        for fix,tol,w in options:
            out=iam.convert(source,params,target,fix_n=fix,xtol=tol,
                            **({'weight':custom} if w else {}))
            emit('convert',(source,tuple(params.values()),target,fix,tol,w),out)

a=np.linspace(0,90,5)
y=iam.martin_ruiz(a,.14)*[1.2,1.01,.95,1,.98]
for model in ['martin_ruiz','physical','ashrae']:
    for w in [0,1]:
        out=iam.fit(a,y,model,**({'weight':custom} if w else {}))
        emit('fit',(tuple(a),tuple(y),model,w),out)
save()
