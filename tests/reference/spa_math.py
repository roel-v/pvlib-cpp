"""Adapt pvlib tests/test_spa.py example, issue 2207 and delta T boundaries."""
from scalar_cases import case, save
from pvlib import spa as s

for args in [(2000,1,1,12,0,0), (1999,1,1,0,0,0), (1987,1,27,0,0,0),
             (1987,6,19,12,0,0), (1988,1,27,0,0,0), (1988,6,19,12,0,0),
             (1900,1,1,0,0,0), (1600,1,1,0,0,0), (1600,12,31,0,0,0),
             (837,4,10,7,12,0), (-123,12,31,0,0,0), (-122,1,1,0,0,0),
             (-1000,7,12,12,0,0), (-1000,2,29,0,0,0), (-1001,8,17,21,36,0),
             (-4712,1,1,12,0,0)]:
    case(s.julian_day_dt, *args, 0)
case(s.julian_day_dt, 2003, 10, 17, 19, 30, 30, 1)
for y in [-500, 500, 1600, 1700, 1800, 1860, 1900, 1920, 1941, 1961, 1986, 2005, 2050, 2150]:
    for year in (y-1, y, y+1):
        for month in (1, 12):
            case(s.calculate_deltat, year, month)
case(s.calculate_deltat, 1985, 2)
for t in [-2208988800., 0., 946728000., 1066419030., 1710915600., 4102444800.]:
    jd = case(s.julian_day, t)
    jde = case(s.julian_ephemeris_day, jd, 67)
    jc = case(s.julian_century, jd)
    c = case(s.julian_ephemeris_century, jde)
    m = case(s.julian_ephemeris_millennium, c)
    r = case(s.heliocentric_radius_vector, m)
    theta = case(s.geocentric_longitude, case(s.heliocentric_longitude, m))
    beta = case(s.geocentric_latitude, case(s.heliocentric_latitude, m))
    angles = [case(fn, c) for fn in (s.mean_elongation, s.mean_anomaly_sun, s.mean_anomaly_moon,
                                     s.moon_argument_latitude, s.moon_ascending_longitude)]
    nutation = [0., 0.]
    s.longitude_obliquity_nutation(c, *angles, nutation)
    psi, deps = nutation
    eps = case(s.true_ecliptic_obliquity, case(s.mean_ecliptic_obliquity, m), deps)
    lam = case(s.apparent_sun_longitude, theta, psi, case(s.aberration_correction, r))
    v = case(s.apparent_sidereal_time, case(s.mean_sidereal_time, jd, jc), psi, eps)
    alpha = case(s.geocentric_sun_right_ascension, lam, eps, beta)
    delta = case(s.geocentric_sun_declination, lam, eps, beta)
    case(s.equation_of_time, case(s.sun_mean_longitude, m), alpha, psi, eps)
    lat, lon, alt = 39.742476, -105.1786, 1830.14
    h = case(s.local_hour_angle, v, lon, alpha)
    xi = case(s.equatorial_horizontal_parallax, r)
    u = case(s.uterm, lat)
    x = case(s.xterm, u, lat, alt)
    y = case(s.yterm, u, lat, alt)
    da = case(s.parallax_sun_right_ascension, x, xi, h, delta)
    case(s.topocentric_sun_right_ascension, alpha, da)
    dec = case(s.topocentric_sun_declination, delta, x, y, xi, da, h)
    hp = case(s.topocentric_local_hour_angle, h, da)
    el = case(s.topocentric_elevation_angle_without_atmosphere, lat, dec, hp)
    de = case(s.atmospheric_refraction_correction, 820, 11, el, .5667)
    case(s.topocentric_zenith_angle, case(s.topocentric_elevation_angle, el, de))
    case(s.topocentric_azimuth_angle, case(s.topocentric_astronomers_azimuth, hp, dec, lat))
for e in [-.83338, -.26667-.5667, -.83336, 0., 90.]:
    case(s.atmospheric_refraction_correction, 1013.25, 12, e, .5667)
import numpy as np
import pandas as pd
from pvlib import solarposition as sp

for t, lat, lon, alt, pressure, temp in [
        (1066419030., 39.742476, -105.1786, 1830.14, 82000, 11),
        (1710915540., 0, 0, 0, 101325, 12), (0., -30, 140, 4000, 61000, -10),
        (1710914820., 0, 0, 0, 101325, 20), (946728000., 50, 0, 0, 0, 30)]:
    utc = pd.to_datetime([t], unit='s', utc=True)
    pos = sp.spa_python(utc, lat, lon, alt, pressure, temp).iloc[0]
    for field in pos.index:
        def reference(*args):
            return pos[field]
        reference.__name__ = "full_eot" if field == "equation_of_time" else field
        case(reference, t, lat, lon, alt, pressure, temp)
save()

