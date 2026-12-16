"""Adapt test_iam.py interpolation and Marion cases from pvlib 0.16.1."""
import numpy as np
from pvlib import iam
from scalar_cases import case, fields, save


def marion_integrate(t, region, n):
    return iam.marion_integrate(iam.ashrae, t, region, n)


def marion_diffuse(model, tilt, b):
    return iam.marion_diffuse(model, tilt, b=b)


for t in [20, 0, 90, 150, np.nan]:
    for region,n in [('sky',180),('ground',180),('horizon',1800)]:
        case(marion_integrate,t,region,n)
for model in ['physical','ashrae','martin_ruiz','schlick']:
    fields(iam.marion_diffuse,model,20)
fields(marion_diffuse,'ashrae',20,.04)
for method in ['linear','quadratic','cubic','nearest','nearest-up','zero','slinear','previous','next']:
    for x,y in [((0.,45.,65.,75.),(1.,.9,.8,.6)),
                ((5.,15.,44.,62.,73.,85.),(.96,.97,.94,.87,.77,.13))]:
        for a in [-55.,0.,5.,10.,20.,55.,60.,73.,80.,90.]:
            case(iam.interp,a,x,y,method)
save()
