"""pvlib 0.16.1 test_irradiance.py day and epoch cases."""
from scalar_cases import case, save
from pvlib.irradiance import get_extra_radiation

for day in [1, 60, 120.5, 180, 300, 365, 366]:
    for method in ["asce", "Spencer", "nrel"]:
        case(get_extra_radiation, day, 1366.1, method)
        case(get_extra_radiation, day, 1366.1, method, 2012)
save()
