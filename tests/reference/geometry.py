"""Adapt test_tracking.py and test_shading.py from pvlib 0.16.1."""
import numpy as np
from pvlib import shading as s, tracking as t
from scalar_cases import case, fields, save


def shaded_fraction1d(z,az,axis,rotation,width,pitch,tilt=0,offset=0,slope=0,other=None):
    return s.shaded_fraction1d(z,az,axis,rotation,collector_width=width,pitch=pitch,
            axis_tilt=tilt,surface_to_axis_offset=offset,cross_axis_slope=slope,
            shading_row_rotation=other)


for z in [60,79,90]:
    case(shaded_fraction1d,z,90,180,30,5.7735,5)
for direct,diffuse,fraction,blocks in [(846.59,59.42,.09,16),(851.9,59.4,.04*.64,1),
                                       (862.86,58.4,.17*.45,3),(500,100,.25,2.4)]:
    case(s.direct_martinez,direct+diffuse,direct,fraction,blocks,16)
for a in [0,5,20,45,75,90,120,180,np.nan]:
    mask=case(s.masking_angle_passias,a,.5)
    case(s.sky_diffuse_passias,mask)
    for h in [0,.5,1.]:
        case(s.ground_angle,a,.5,h)
        case(s.masking_angle,a,.5,h)
    tilt=case(t.calc_axis_tilt,155,a,180)
    case(t.calc_cross_axis_tilt,155,a,180,tilt)
for z,az in [(10,180),(0,90),(60,110),(75,240),(89.99,85),(90,265),
             (90.001,270),(100,220),(np.nan,90),(45,np.nan)]:
    fields(t.singleaxis,z,az)
    fields(t.singleaxis,z,az,-8,180,(-50,65),1,.4,6.)
    fields(t.singleaxis,z,az,20,150,55,0,.4,5.)
    case(s.projected_solar_zenith_angle,z,az,5,170)
    case(shaded_fraction1d,z,az,180,30,2,4,10,.15,4,45)
for a in [-90,-45,0,45,90]:
    fields(t.calc_surface_orientation,a)
    fields(t.calc_surface_orientation,a,10.,180.)
save()
