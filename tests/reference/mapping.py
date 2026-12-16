"""pvlib-python iotools/solcast.py and solargis.py ParameterMap."""
from pvlib.iotools import solcast, solargis
from scalar_cases import counts, rows, save
for module in [solcast,solargis]:
    name=module.__name__.split('.')[-1]
    for i, entry in enumerate(module.VARIABLE_MAP):
        source=getattr(entry,name+'_name')
        rows.append('{ const auto& item='+name+'::variable_map().at('+str(i)+');')
        rows.append(f'if(item.source!="{source}"||item.pvlib_name!="{entry.pvlib_name}")return 1;')
        for x in [-35., 0., 180., 410.]:
            rows.append(f'check("{name}",{counts[name]},item.conversion({x}),{entry.conversion(x)});')
            counts[name]+=1
        rows.append('}')
save()
