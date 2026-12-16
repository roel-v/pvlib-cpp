"""Exercise the native callback against installed ephem without importing pvlib."""
import subprocess
import sys
import ephem

assert ephem.__version__=='4.2.1'
with subprocess.Popen([sys.argv[1],'--live'],text=True,stdin=subprocess.PIPE,
                      stdout=subprocess.PIPE) as test:
    for line in test.stdout:
        if not line.startswith('query '):
            print(line,end='')
            continue
        _, lat, lon, alt, pressure, temp, horizon, date, attr = line.split()
        site=ephem.Observer()
        site.lat,site.lon=lat,lon
        site.elevation=float(alt)
        site.pressure=float(pressure)/100
        site.temp=float(temp)
        site.horizon=horizon
        site.date=float(date)
        sun=ephem.Sun()
        if attr.startswith(('next_','previous_')):
            x=getattr(site,attr)(sun)
        else:
            sun.compute(site.date if attr=='earth_distance' else site)
            x=getattr(sun,attr)
        print(float(x),file=test.stdin,flush=True)
    sys.exit(test.wait())
