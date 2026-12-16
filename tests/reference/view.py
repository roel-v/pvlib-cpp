"""Adapt test_utils and test_losses_models from pvlib 0.16.1 bifacial."""
import numpy as np
from pvlib.bifacial import utils as u, loss_models as losses
from scalar_cases import case, save


def vf_ground_sky_2d(*args):
    return u.vf_ground_sky_2d(*args).item()


def vf_ground_sky_2d_integ(t,g,h,p,n,g0,g1):
    return u.vf_ground_sky_2d_integ(t,g,h,p,n,g0=g0,g1=g1)


for t in [-180.,-70.,-30.,0.,30.,70.,90.,135.,180.]:
    for x in [0.,.5,1.]:
        case(vf_ground_sky_2d,t,.5,x,2.,1.,1)
        case(u.vf_row_ground_2d,t,.5,x)
        case(u.vf_row_sky_2d,t,.5,x)
    case(u.vf_row_ground_2d_integ,t,.5)
    case(u.vf_row_sky_2d_integ,t,.5)
    case(u.vf_row_sky_2d_integ,t,.5,.5,.5)
    for a,b in [(0.,1.),(.2,.6)]:
        case(vf_ground_sky_2d_integ,t,.5,1.,2.,10,a,b)
        case(u.vf_row_ground_2d_integ,t,.5,1.,2.,.1,.9,10,a,b)
        case(u.vf_row_sky_2d_integ,t,.5,a,b)
for r in [0.,.05,.1,.15,.2,.25,np.nan]:
    case(losses.power_mismatch_deline,r)
    case(losses.power_mismatch_deline,r,(0.,.2,2.),.8)
save()
