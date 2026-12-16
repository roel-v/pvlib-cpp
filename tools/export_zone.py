"""Export a bounded IANA transition table from the pinned tzdata package."""
from datetime import datetime, timezone
from zoneinfo import ZoneInfo, reset_tzpath
import sys
import tzdata

assert tzdata.__version__ == '2026.6'
reset_tzpath([])
key, first, last, target = sys.argv[1:]
zone = ZoneInfo(key)
start, stop = [int(datetime(int(y),1,1,tzinfo=timezone.utc).timestamp())
               for y in (first,last)]
if stop <= start:
    raise ValueError('Expected a nonempty interval')


def offset(t):
    return int(datetime.fromtimestamp(t, zone).utcoffset().total_seconds())


with open(target,'x',newline='\n') as out:
    previous = offset(start)
    print(key,start,stop,previous,file=out)
    # Locate individual changes to one-second resolution within each UTC day.
    for left in range(start,stop,86400):
        right = left+86399
        if offset(right) == previous:
            continue
        while left < right:
            mid = (left+right)//2
            if offset(mid)==previous:
                left = mid+1
            else:
                right = mid
        previous = offset(left)
        print(left,previous,file=out)
