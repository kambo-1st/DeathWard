"""Compare matched player captures. Usage: python3 canyon-coat-metrics.py REFERENCE BEFORE AFTER"""
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter


def frame(directory, name):
    with Image.open(directory / (name + '.png')) as image:
        assert image.size == (1280, 800)
        return np.asarray(image.convert('RGB').crop((565, 318, 715, 458)), dtype=float)


def lab(rgb):
    """sRGB to CIELAB with the D65 white point."""
    c = rgb / 255
    linear = np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    xyz = linear @ [[.4124564, .2126729, .0193339],
                    [.3575761, .7151522, .1191920],
                    [.1804375, .0721750, .9503041]]
    t = xyz / [.95047, 1, 1.08883]
    d = 6 / 29
    x, y, z = np.moveaxis(np.where(t > d**3, np.cbrt(t), t / (3*d**2) + 4/29), -1, 0)
    return np.stack((116*y - 16, 500*(x-y), 200*(y-z)), axis=-1)


def sample(path, name, mask_name):
    rgb = frame(path, name)
    body = frame(path, mask_name)[:, :, 0] >= 128
    rows, cols = np.where(body)
    assert len(rows) > 1000 and rows.min() >= 8 and cols.min() >= 8
    assert rows.max() < body.shape[0]-8 and cols.max() < body.shape[1]-8
    surround = np.asarray(Image.fromarray(body).convert('L').filter(ImageFilter.MaxFilter(15))) > 0
    y = rgb @ [.2126, .7152, .0722]
    gap = y[surround & ~body].mean() - y[body].mean()
    # Measure the middle third of each character's own projected height.
    # The donor's scarf and poncho extend beyond the Western jacket.
    height = (np.arange(body.shape[0])[:, None]-rows.min()) / np.ptp(rows)
    middle = body & (height >= 1/3) & (height < 2/3)
    colour = lab(rgb)
    edges = []
    for axis in (0, 1):
        for offset in (-3, 3):
            inside = middle & ~np.roll(body, offset, axis=axis)
            delta = colour[inside] - np.roll(colour, offset, axis=axis)[inside]
            edges.extend(np.linalg.norm(delta, axis=1))
    assert edges and middle.any()
    return [y[body].mean(), gap, np.mean(edges), *rgb[middle].mean(axis=0)]


def report(group, names):
    results = []
    for name in names:
        turn = name.startswith('turn-')
        source = name + '-source'
        native = name + ('-trim' if turn else '-roughshod')
        mask = name + ('-mask' if turn else '-roughshod-mask')
        rows = [sample(reference, source + ('-under' if name in faded else ''), source + '-mask'),
                sample(before, native, mask), sample(after, native, mask)]
        for version, values in zip(('source', 'before', 'after'), rows):
            line(name, version, values)
        results.append(rows)
    data = np.asarray(results)
    for i, version in enumerate(('before', 'after'), start=1):
        line(group+'-MAE', version, np.abs(data[:, i]-data[:, 0]).mean(axis=0))


def line(name, version, values):
    print(name, version, *(f'{x:.3f}' for x in values), sep='\t')


reference, before, after = map(Path, sys.argv[1:])
views = {}
for file, total in [('camera.json', 8), ('camp-player.json', 5)]:
    views[file] = json.loads((reference/file).read_text())
    assert len(views[file]) == total
    for capture in (before, after):
        native = json.loads((capture/file).read_text())
        assert len(native) == total
        for a, b in zip(views[file], native):
            assert a['name'] == b['name']
            for key in ('x', 'z', 'floor', 'feet', 'height', 'eye', 'span', 'alpha', 'sole'):
                if key in a:
                    assert np.linalg.norm(np.subtract(a[key], b[key])) < (.003 if key == 'feet' else .00005)
faded = {v['name'] for v in views['camera.json'] if v['alpha'] < 1}
print('view\tversion\tbody\tgap\tmiddle-edge-DE76\tmiddle-red\tmiddle-green\tmiddle-blue')
report('camera', [v['name'] for v in views['camera.json']])
report('stair', [f'turn-{i}' for i in range(8)])
report('camp', [v['name'] for v in views['camp-player.json']])
