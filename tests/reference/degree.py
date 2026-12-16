from scalar_cases import case, save
from pvlib import tools

for fn in (tools.sind, tools.cosd, tools.tand):
    for x in range(-360, 361, 15):
        case(fn, x)
for fn in (tools.asind, tools.acosd, tools.atand):
    for x in [-2, -1, -.75, -.5, 0, .5, .75, 1, 2, float('nan'), float('inf')]:
        case(fn, x)
save()
