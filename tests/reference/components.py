"""pvlib-python tests/test_pvsystem.py and tests/iotools/test_panond.py."""
import io
import json
from pvlib import pvsystem, iotools
from pvlib.iotools.panond import _parse_panond
from scalar_cases import rows, save, literal

csv = '''Name,Power W,ADRCoefficients
Units,W,1
key,key,key
"A,B-1",12.5,[1 2 3]
A B.1,13,[3 2 1]
'''
pan = '''PVObject_=Module
  Voc=49.9
  Profile
    Point=50.0,0.98
  Cells=72
End
'''
sam = pvsystem._parse_raw_sam_df(io.StringIO(csv))
data = _parse_panond(io.StringIO(pan))['PVObject_']
rows.extend(['std::istringstream csv('+json.dumps(csv)+'), pan('+json.dumps(pan)+');',
             'auto db=retrieve_sam(csv);auto obj=read_panond(pan).at("PVObject_");',
             f'require(db.names==Strings{literal(tuple(sam.columns))});',
             f'require(db.fields==Strings{literal(tuple(sam.index))});',
             f'check("power",0,number(db.rows.at(0).at(0)),{sam.iloc[0,0]});',
             'require(std::get<Numbers>(db.rows.at(1).at(1))==Numbers'+literal(tuple(sam.iloc[1,1]))+');',
             f'check("voc",0,number(obj.at("Voc").value),{data["Voc"]});',
             f'check("cells",0,std::get<long long>(obj.at("Cells").value),{data["Cells"]});',
             'require(std::get<Numbers>(obj.at("Profile").at("Point").value)==Numbers'+literal(tuple(data["Profile"]["Point"]))+');'])
rows.append('if(argc==2){')
for name, key in [
    ('cecmod','Itek_Energy_LLC_iT_300_HE'),
    ('sandiamod','Canadian_Solar_CS6X_300M__2013_'),
    ('adrinverter','Sainty_Solar__SSI_4K4U_240V__CEC_2011_'),
    ('cecinverter','ABB__PVI_3_0_OUTD_S_US__208V_'),
    ('sandiainverter','ABB__PVI_3_0_OUTD_S_US__208V_')]:
    frame = pvsystem.retrieve_sam(name)
    rows.append('{ auto lib=retrieve_sam("'+name+'",root/"pvlib/data");')
    rows.append(f'require(lib.fields==Strings{literal(tuple(frame.index))});')
    rows.append(f'require(lib.names.size()=={len(frame.columns)});')
    rows.append(f'require(lib.names.at({frame.columns.get_loc(key)})=="{key}");'+'}')
rows.append('}')
save()
