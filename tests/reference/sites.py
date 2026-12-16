"""pvlib tests/test_location.py."""
import pandas as pd
from pvlib import location
from scalar_cases import counts, rows, literal, save
import numpy as np


def emit(k, call, value):
    rows.append(f'check("{k}", {counts[k]}, {call}, {literal(float(value))});')
    counts[k]+=1

for lat,lon,alt,zone,h in [(32.2,-111,700,"Etc/GMT+7",-7),(52,5,0,"Etc/GMT-1",1)]:
    loc=location.Location(lat,lon,tz=zone,altitude=alt)
    idx=pd.date_range('2024-06-21',periods=4,freq='6h',tz=zone)
    pos=loc.get_solarposition(idx)
    events=loc.get_sun_rise_set_transit(idx)
    rows.append('{ Location loc('+','.join(map(str,[lat,lon,alt,h]))+');')
    for i,t in enumerate(idx):
        rows.append('{ double t='+str(t.timestamp())+';auto p=loc.get_solarposition(t);')
        for k in pos:
            emit(k,'p.'+k,pos[k].iloc[i])
        for model in ['young1994','kastenyoung1989']:
            am=loc.get_airmass(solar_position=pos,model=model)
            for k in am:
                emit(k,'loc.get_airmass(p,"'+model+'").'+k,am[k].iloc[i])
        for model in ['ineichen','haurwitz','simplified_solis']:
            kw={'linke_turbidity':3} if model=='ineichen' else {}
            cs=loc.get_clearsky(idx,model=model,**kw)
            for k in cs:
                emit(k,'loc.get_clearsky(t,"'+model+'",3).'+k,cs[k].iloc[i])
        for k in events:
            emit('spa_'+k,'loc.get_sun_rise_set_transit(t).'+k,events[k].iloc[i].value/1e9)
        rows.append('}')
    rows.append('}')
rows.append('if(argc==2){std::ifstream grid(argv[1],std::ios::binary);')
for lat,lon in [(0,0),(32.2,-111),(52,5),(90,-180)]:
    emit('alt',f'lookup_altitude(grid,{lat},{lon})',location.lookup_altitude(lat,lon))
rows.append('}')
save()
