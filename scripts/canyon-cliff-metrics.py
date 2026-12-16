"""Measure the actual screenshots, without alignment, rescaling or colour adjustment."""
from pathlib import Path
import json
import sys
import numpy as np
from PIL import Image, ImageFilter
from scipy.spatial import cKDTree

root = Path(sys.argv[1] if len(sys.argv)>1 else 'build/rock-audit')
failures = []
exact = '--exact' in sys.argv
print('| View | Rock pixels (union) | Unmatched | IoU | Mean RGB error | 99th percentile |')
print('| --- | ---: | ---: | ---: | ---: | ---: |')
views = json.loads((root/'views.json').read_text())
if exact:
    # A short or repeated camera list must not pass the full dry-floor check.
    names = {v['name'] for v in views}
    assert len(names) == len(views) == 42
    for seed, percent in ((424,110), (39216,111), (49314,75), (879,150)):
        assert f'floor-{percent}-rooms{14 if seed != 879 else 15}-seed{seed}' in names
for v in views:
    name = v['name']
    def read(who, suffix=''):
        image = Image.open(root/f'{name}-{who}{suffix}.png')
        assert image.size == (1280,800)
        return image.convert('RGB') if not suffix else image.convert('L')
    engines = ('dust-devils', 'roughshod')
    a, b = [np.asarray(read(who,'-mask'))>127 for who in engines]
    union, common = (a | b).sum(), (a & b).sum()
    assert common > 50000 and union < a.size
    # Ignore 3 pixels at the sand boundary. Include the internal facet edges,
    # shadows, upper ledges, plateaux and every captured viewing direction.
    valid = np.asarray(Image.fromarray((a & b).astype('uint8')).filter(ImageFilter.MinFilter(7))) > 0
    x,y = [np.asarray(read(who),dtype='int16') for who in engines]
    delta = abs(x-y)[valid]
    mae, p99 = delta.mean(), np.percentile(delta,99)
    print(f'| {name} | {union} | {union-common} | {common/union:.6%} | {mae:.3f} | {p99:.1f} |')
    if common/union < .9999 or mae > 1 or p99 > 8:
        failures.append(name)

print('\n| Survey | Dust Devils vertices | Roughshod vertices | Max distance in either direction |')
print('| --- | ---: | ---: | ---: |')
distances = []
for v in views:
    name = v['name']
    if not name.startswith(('mouth-', 'west-', 'ridge-', 'floor-')):
        continue
    a,b = [np.fromfile(root/f'{name}-{who}.xyz', dtype='<f4').reshape(-1,3) for who in engines]
    # Multiplicity varies with native clip triangles at the sand and the
    # rim closure. A vertex must have a counterpart in both directions.
    def max_nearest(x,y):
        return cKDTree(x).query(y)[0].max()
    maximum=max(max_nearest(a,b),max_nearest(b,a))
    distances.append(maximum)
    print(f'| {name} | {len(a)} | {len(b)} | {maximum:.8f} |')
    if not np.isfinite(maximum) or maximum > (0 if exact else .00005):
        failures.append(name+' vertices')
if distances:
    print(f'\nExact vertex sets: {distances.count(0)} of {len(distances)}')
if exact:
    assert len(distances) == 23

# The dedicated river audit has no isolated plateau fixture.
river_only = views and all(v.get('survey', {}).get('ford') for v in views)
if river_only:
    assert len(views) == 8 and {v['name'].split('-')[0] for v in views} == {'floor','fall'}
else:
    original, native = [np.loadtxt(root/f'mesa-{who}.txt') for who in engines]
    if original.shape != native.shape or not np.array_equal(original[:,:2], native[:,:2]):
        sys.exit('Different mesa decoration counts, rooms, ordering or asset categories')
    change = abs(original[:,2:]-native[:,2:])
    print('\n| Plateau | Rocks | Cacti | Max X/Z error | Max height error | Max yaw error |')
    print('| --- | ---: | ---: | ---: | ---: | ---: |')
    for room,label in [(2,'West'), (3,'East')]:
        here = original[:,0]==room
        plants = int(original[here,1].sum())
        d = change[here]
        print(f'| {label} | {here.sum()-plants} | {plants} | {d[:,:2].max():.8f} | {d[:,2].max():.8f} | {d[:,3].max():.8f} |')
    if change.max() > .00005:
        failures.append('mesa dressing')

# One wall export per survey, regardless of secondary camera angles. This
# comparison includes the base at sand height and preserves triangle order.
# canyon-cliff-caps.py separately checks the original faces and rim closure.
if exact or '--walls' in sys.argv:
    print('\n| Survey | Source columns | Native columns | Unequal vertex entries |')
    print('| --- | ---: | ---: | ---: |')
    measured = 0
    for v in views:
        name = v['name']
        if not name.startswith(('west-', 'ridge-', 'floor-')):
            continue
        a,b = [np.fromfile(root/f'{name}-{who}.walls', dtype='<f4').reshape(-1,3) for who in engines]
        # Six bands, two triangles per band, three entries per triangle.
        n = 6 * 2 * 3
        assert all(len(x)>0 and len(x)%n == 0 and np.isfinite(x).all() for x in (a,b))
        equal = a.shape == b.shape
        misses = int(np.any(a!=b,axis=1).sum()) if equal else 'different lengths'
        print(f'| {name} | {len(a)//n} | {len(b)//n} | {misses} |')
        if misses:
            failures.append(name+' ordered walls')
        measured += 1
    assert measured > 0
    if exact:
        assert measured == 19
if failures:
    sys.exit('Outside comparison tolerances: '+', '.join(failures))
