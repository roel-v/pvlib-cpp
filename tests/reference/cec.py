"""Adapt test_cec.py from pvlib 0.16.1 with the optional SSC backend."""
import PySAM
from pvlib.ivtools import sdm
from scalar_cases import counts, rows, literal, save

if PySAM.__version__ != '7.1.1.post1':
    raise ValueError('Check SSC solver version')
args=('polySi',46.6,4.73,58.3,5.05,.0025,-.19659,-.43,96)
result=sdm.fit_cec_sam(*args)
rows.append('auto q=fit_cec_sam('+', '.join(map(literal,args))+');')
for k,v in zip(('il','i0','rs','rsh','a','adjust'),result):
    rows.append(f'check("cec.{k}", 0, q.{k}, {literal(v)});')
    counts[k]+=1
save()
