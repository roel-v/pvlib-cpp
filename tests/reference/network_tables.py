"""NOAA schemas from pvlib 0.16.1."""
import sys
import json
import pvlib
from pvlib.iotools import crn, solrad, surfrad
assert pvlib.__version__=='0.16.1'
with open(sys.argv[1],'x',newline='\n') as out:
    for key,names,widths in [('crn',crn.HEADERS,crn.WIDTHS),
                             ('solrad',solrad.HEADERS,solrad.WIDTHS),
                             ('madison',solrad.MADISON_HEADERS,solrad.MADISON_WIDTHS),
                             ('surfrad',surfrad.SURFRAD_COLUMNS,[])]:
        print('const Strings '+key+'_names{'+', '.join(map(json.dumps,names))+'};',file=out)
        if widths:
            print('const Widths '+key+'_widths{'+', '.join(map(str,widths))+'};',file=out)
    for m in [crn,surfrad]:
        print('const Mapping '+m.__name__.split('.')[-1]+'_map{',file=out)
        for k,v in m.VARIABLE_MAP.items():
            print('    {'+json.dumps(k)+','+json.dumps(v)+'},',file=out)
        print('};',file=out)
    print('const std::map<std::string,double> sentinels{',file=out)
    for k,v in crn.NAN_DICT.items():
        print('    {'+json.dumps(k)+','+str(v[0])+'},',file=out)
    print('};',file=out)
