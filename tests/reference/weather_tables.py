"""Extract file layouts from installed pvlib 0.16.1."""
import ast
import inspect
import json
import re
import sys
import pvlib
from pvlib.iotools import tmy, epw

assert pvlib.__version__ == '0.16.1'


def constant(fn, k):
    for node in ast.parse(inspect.getsource(fn)).body[0].body:
        if isinstance(node, ast.Assign) and ast.unparse(node.targets[0]) == k:
            return ast.literal_eval(node.value)
    raise KeyError(k)


with open(sys.argv[1], 'x', newline='\n') as out:
    def emit(kind,name,values):
        print('const',kind,name+'{',file=out)
        for v in values:
            print('    '+json.dumps(v).replace('[','{').replace(']','}')+',',file=out)
        print('};',file=out)
    emit('Strings','epw_names',constant(epw._parse_epw,'colnames'))
    emit('Strings','tm2_names',constant(tmy.read_tmy2,'columns').split(','))
    emit('std::vector<int>','widths',[int(n)*(-1 if k=='s' else 1)
         for n,k in re.findall(r'%(\d+)([sd])',constant(tmy.read_tmy2,'string'))])
    emit('Mapping','tmy_map',tmy.VARIABLE_MAP.items())
