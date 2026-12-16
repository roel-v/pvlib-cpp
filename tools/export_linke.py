"""Export the installed pvlib 0.16.1 grid to a local row-major binary stream."""
from pathlib import Path
import sys
import h5py
import pvlib

if pvlib.__version__ != '0.16.1':
    raise ValueError('Check the pvlib pin')
path=Path(pvlib.__file__).parent/'data'/'LinkeTurbidities.h5'
with h5py.File(path,'r') as f:
    data=f['LinkeTurbidity']
    if data.shape!=(2160,4320,12) or str(data.dtype)!='uint8':
        raise ValueError('Unexpected grid')
    with Path(sys.argv[1]).open('xb') as output:
        for i in range(0,2160,60):
            output.write(data[i:i+60].tobytes())
