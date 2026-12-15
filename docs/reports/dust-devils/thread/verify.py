"""Recompute the before and after route measurements and preserve matched crops."""
import argparse
import csv
import json
from pathlib import Path
import runpy

import numpy as np
from PIL import Image

report = Path(__file__).resolve().parent
metrics = runpy.run_path(str(report.parents[3] / 'scripts/canyon-route-metrics.py'))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('root', type=Path)
parser.add_argument('--publish', action='store_true')
parser.add_argument('--output', type=Path, default=report, help='Destination for a new comparison with --publish')
parser.add_argument('--paired', action='store_true', help='Compare before/{linux,win} with {linux,win}')
args = parser.parse_args()
report = args.output
views = [f'{route}-{size}' for size in metrics['SIZES'] for route in metrics['ROUTES']]
index = {}


def backdrop_error(folder, view, model, route):
    """Compare the terrain under the route before drawing it. Exclude pins."""
    width = int(view.split('-')[1])
    height = metrics['SIZES'][width]
    scale = min(width / 1586, height / 992)
    points = (np.array(route) - [793, 496]) * scale + [width / 2, height / 2]
    left, top = np.floor(points.min(axis=0)).astype(int) - 24
    right, bottom = np.ceil(points.max(axis=0)).astype(int) + 24
    box = tuple(map(int, (left, top, right, bottom)))
    assert 0 < left < right < width and 0 < top < bottom < height
    y, x = np.mgrid[top:bottom, left:right] + .5
    field = np.zeros(x.shape, dtype=bool)
    for u, v in points:
        field |= (x-u)**2 + (y-v)**2 <= 9**2
    for _, u, v, diameter in model['positions']:
        field &= (x-u)**2 + (y-v)**2 > ((diameter/2 + 6)*1.15 + 1)**2
    layers = []
    for side in ('source', 'roughshod'):
        with Image.open(folder / f'{view}-off-{side}.png') as image:
            layers.append(np.asarray(image.crop(box).convert('RGB')).astype('int16'))
    return round(float(abs(layers[0] - layers[1])[field].mean()), 4), box


for system, old in [('linux', 'before'), ('win', 'previous')]:
    if args.paired:
        old = Path('before') / system
    pairs = [args.root / name / 'routes' for name in (old, system)]
    references = [json.loads((folder / 'reference.json').read_text()) for folder in pairs]
    assert references[0] == references[1] and set(references[0]) == set(views)
    rows = []
    for name in views:
        inputs = [json.loads((folder / (name + '.json')).read_text()) for folder in pairs]
        assert inputs[0] == inputs[1], name
        model = references[0][name]
        cells = []
        values = []
        for folder in pairs:
            row = metrics['measure'](folder, folder, name, model)
            plate, box = backdrop_error(folder, name, model, inputs[0]['route'])
            values.append([row[4], row[5], row[6], plate])
            assert row[2] < .002 and row[3] > 0
            if args.publish:
                for side in ('roughshod', 'source'):
                    with Image.open(folder / f'{name}-atlas-{side}.png') as image:
                        cells.append(image.crop(box).convert('RGB'))
        if args.publish:
            w, h = cells[0].size
            strip = Image.new('RGB', (4*w, h))
            for i, crop in enumerate(cells):
                strip.paste(crop, (w*i, 0))
            target = report / f'{system}-{name}.webp'
            strip.save(target, lossless=True, exact=True)
            with Image.open(target) as saved:
                assert saved.convert('RGB').tobytes() == strip.tobytes()
        rows.append([name, row[1], row[2], *values[0], *values[1]])
        index[system+'-'+name] = values
    measurements = np.array([row[3:] for row in rows]).reshape(-1, 2, 4)
    for label, fn in [('mean', np.mean), ('min', np.min), ('max', np.max)]:
        print(system, label, fn(measurements, axis=0).round(5).tolist())
    print(system, 'improved counts', ((measurements[:, 1]-measurements[:, 0]) * [-1, 1, 1, -1] > 0).sum(axis=0))
    if args.publish:
        with (report / (system+'-routes.tsv')).open('w', newline='') as f:
            writer = csv.writer(f, delimiter='\t', lineterminator='\n')
            writer.writerow(['View', 'Points', 'Projection error'] + [a+' '+b for a in ('Previous', 'Current')
                              for b in ('mean RGB error', 'overlap', 'light overlap', 'background error')])
            writer.writerows(rows)

if args.publish:
    (report / 'metrics.js').write_text('const measurements = '+json.dumps(index, indent=1)+';\n')
