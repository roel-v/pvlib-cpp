"""pvlib 0.16.1 tests/spectrum/test_{response,irradiance,mismatch}.py."""
import pandas as pd
from pvlib import spectrum as s
from scalar_cases import counts, rows, literal, save


def emit(k, call, values):
    for i, x in enumerate(values):
        rows.append(f'check("{k}", {counts[k]}, {call}[{i}], {literal(x)});')
        counts[k] += 1


for grid in [None, [250, 290, 350, 471, 910, 1111, 1200]]:
    sr = s.get_example_spectral_response(grid)
    arg = '' if grid is None else literal(tuple(grid))
    rows.append('{ auto sr = get_example_spectral_response(' + arg + ');')
    emit('response', 'sr.values', sr)
    emit('wavelength', 'sr.nm', sr.index)
    for norm in (0, 1):
        qe = s.sr_to_qe(sr, normalize=norm)
        rows.append('{ auto qe = sr_to_qe(sr,' + str(norm) + ');')
        emit('qe', 'qe.values', qe)
        emit('sr', f'qe_to_sr(qe,{norm}).values', s.qe_to_sr(qe, normalize=norm))
        rows.append('}')
    rows.append('}')
sun = pd.Series([1., 3., 2., 1.], index=[330, 515, 770, 1080])
ref = pd.Series([4., 1., 2.], index=[310, 700, 1250])
sr = s.get_example_spectral_response()
rows.append('Spectrum sun{{330,515,770,1080},{1,3,2,1}}, ref{{310,700,1250},{4,1,2}};')
rows.append(f'check("ape",0,average_photon_energy(sun),{s.average_photon_energy(sun)});')
rows.append('check("ape",1,average_photon_energy({{400,500},{0,0}}),missing);')
rows.append('check("mismatch",0,calc_spectral_mismatch_field(get_example_spectral_response(),sun,ref),'
            + literal(s.calc_spectral_mismatch_field(sr,sun,ref)) + ');')
rows.append('check("interp",0,standard.global.values.at(1),2.5);')
rows.append('check("interp",1,standard.direct.values.at(2),0);')
rows.append('if(argc==2){std::ifstream input(argv[1]);auto full=get_reference_spectra(input);')
for col, values in s.get_reference_spectra().items():
    rows.append(f'check("{col}",0,average_photon_energy(full.{col}),{s.average_photon_energy(values)});')
rows.append('}')
save()
