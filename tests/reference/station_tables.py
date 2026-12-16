"""pvlib-python 0.16.1 iotools variable maps."""
import sys
import json
import pvlib
from pvlib.iotools import srml, solaranywhere, psm4
assert pvlib.__version__=='0.16.1'
with open(sys.argv[1],'x',newline='\n') as out:
    for m in [srml,solaranywhere,psm4]:
        print('const Mapping '+m.__name__.split('.')[-1]+'_map{',file=out)
        for k,v in m.VARIABLE_MAP.items():
            print('    {'+json.dumps(k)+','+json.dumps(v)+'},',file=out)
        print('};',file=out)
