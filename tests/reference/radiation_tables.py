"""pvlib-python 0.16.1 iotools/bsrn.py and sodapro.py."""
import sys
import json
import pvlib
from pvlib.iotools import bsrn,sodapro
assert pvlib.__version__=='0.16.1'
with open(sys.argv[1],'x',newline='\n') as out:
    print('const std::map<std::string,Layout> layouts{',file=out)
    for k in ['0100','0300','0500']:
        names, bounds = [getattr(bsrn,'BSRN_LR'+k+'_'+v) for v in ['COLUMNS','COL_SPECS']]
        print('{"'+k+'",{{'+','.join(map(json.dumps,names))+'},{'+
              ','.join('{%d,%d}'%tuple(x) for x in bounds)+'}}},',file=out)
    print('};',file=out)
    for key,m in [('cams_map',sodapro.VARIABLE_MAP),('period',sodapro.SUMMATION_PERIOD_TO_TIME_STEP)]:
        print('const Mapping '+key+'{',file=out)
        for k,v in m.items():
            print('    {'+json.dumps(k)+','+json.dumps(v)+'},',file=out)
        print('};',file=out)
    print('const Strings integrated_names{'+','.join(map(json.dumps,sodapro.CAMS_INTEGRATED_COLUMNS))+'};',file=out)
