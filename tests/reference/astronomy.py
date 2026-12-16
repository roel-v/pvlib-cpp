"""pvlib 0.16.1 tests/test_solarposition.py, ephem raw primitives."""
import pandas as pd
import ephem
from pvlib import solarposition as sol
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(np.asarray(value).item())});')
    counts[k]+=1

assert ephem.__version__=='4.2.1'
lat,lon=32.2,-111
obs=ephem.Observer()
obs.lat=str(lat)
obs.lon=str(lon)
obs.elevation=700
obs.temp=12
sun=ephem.Sun()
for date in ['2014-10-10 15:30','2024-06-21 03:00']:
    idx=pd.DatetimeIndex([date],tz='UTC')
    stamp=idx[0]
    rows.append('{ double t='+str(stamp.timestamp())+';')
    obs.date=ephem.Date(stamp)
    values=[]
    for p in (1013.25,0):
        obs.pressure=p
        sun.compute(obs)
        values.extend([float(sun.alt),float(sun.az)])
    sun.compute(ephem.Date(stamp))
    values.append(sun.earth_distance)
    obs.pressure=1013.25
    for direction in ['next','previous']:
        for k in ['rising','setting','transit']:
            values.append(float(getattr(obs,direction+'_'+k)(sun)))
    rows.append('raw='+literal(tuple(values))+';cursor=0;auto point=pyephem(engine,t,site);')
    for k,v in sol.pyephem(idx,lat,lon,700).items():
        emit(k,'point.'+k,v.iloc[0])
    emit('distance','pyephem_earthsun_distance(engine,t)',sol.pyephem_earthsun_distance(idx).iloc[0])
    for direction in ['next','previous']:
        rows.append('{auto e=sun_rise_set_transit_ephem(engine,t,site,"'+direction+'");')
        for k,v in sol.sun_rise_set_transit_ephem(idx,lat,lon,direction,700).items():
            emit('spa_'+k,'e.'+k,v.iloc[0].timestamp())
        rows.append('}')
    rows.append('}')
t0=pd.Timestamp('2014-10-10 13:00',tz='UTC')
t1=t0+pd.Timedelta(hours=4)
for attr,target in [('alt',24.7),('az',116.3)]:
    v=np.radians(target)
    root=sol.calc_time(t0,t1,lat,lon,attr,v,altitude=700)
    rows.append(f'if(live && std::abs(calc_time(engine,{t0.timestamp()},{t1.timestamp()},site,"{attr}",{v})-{root.timestamp()})>.002)return 1;')
save()
