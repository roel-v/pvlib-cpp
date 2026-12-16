"""Optional solarfactors engine for pvlib-cpp. See LICENSE.pvlib and THIRD_PARTY.md."""
import sys
import numpy as np
import pandas as pd
from pvfactors.run import run_timeseries_engine

count,index,axis,gcr,h,w,rf,rb,band=sys.stdin.readline().split()
rows=[line.split() for line in sys.stdin if line.strip()]
times=pd.DatetimeIndex([r[0] for r in rows])
dni,dhi,z,az,t,a,albedo=np.array([r[1:] for r in rows],float).T
system=dict(n_pvrows=int(count),axis_azimuth=float(axis),gcr=float(gcr),
            pvrow_height=float(h),pvrow_width=float(w))
optics=dict(rho_front=float(rf),rho_back=float(rb),horizon_band_angle=float(band))


def report(array):
    row=array.ts_pvrows[int(index)]
    return [side.get_param_weighted(key) for key in ('qinc','qabs')
            for side in (row.front,row.back)]


out=run_timeseries_engine(report,system,times,dni,dhi,z,az,t,a,albedo,
                          irradiance_model_params=optics)
for values in zip(*out):
    print(*map(float,values))
