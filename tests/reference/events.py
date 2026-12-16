"""UTC cases from tests/test_spa.py and test_solarposition.py plus polar limits."""
import numpy as np
import pandas as pd
from pvlib import solarposition as sp
from scalar_cases import case, save

for date in ("1994-01-02", "2015-01-02", "2015-04-02", "2015-08-02", "2015-12-02",
             "2024-02-29", "2024-03-20", "2024-06-21", "2024-12-21"):
    midnight = pd.Timestamp(date, tz="UTC")
    for lat, lon in ((35., 0.), (39., -105.), (39.917, 116.383), (0., 180.), (80., -170.)):
        time = midnight + pd.Timedelta(hours=13, microseconds=125000)
        times = pd.DatetimeIndex([time])
        events = sp.sun_rise_set_transit_spa(times, lat, lon, delta_t=64).iloc[0]
        decl = sp.declination_spencer71(time.day_of_year)
        eot = sp.equation_of_time_spencer71(time.day_of_year)
        with np.errstate(invalid="ignore"):
            geom = sp.sun_rise_set_transit_geometric(times, lat, lon, decl, eot)
        results = {"angle": sp.hour_angle(times, lon, eot)[0],
                   "distance": sp.nrel_earthsun_distance(times).iloc[0]}
        for key, g in zip(("sunrise", "sunset", "transit"), geom):
            for prefix, event in (("spa_", events[key]), ("geo_", g[0])):
                results[prefix + key] = np.nan if pd.isna(event) else event.timestamp()-midnight.timestamp()
        results.update(sp.ephemeris(times, lat, lon).iloc[0].to_dict())
        for field, value in results.items():
            def reference(*args):
                return value
            reference.__name__ = field
            case(reference, time.timestamp(), lat, lon, decl, eot)
save()
