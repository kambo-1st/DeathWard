"""Reproduce the three paired wall comparisons from raw audit directories."""
from pathlib import Path
import argparse
import json

import numpy as np
from PIL import Image

CASES = {424: 110, 39216: 111, 49314: 75}


def read_image(root, prefix, suffix=''):
    with Image.open(root / f'{prefix}{suffix}.png') as image:
        assert image.size == (1280, 800)
        return image.convert('L' if suffix else 'RGB')


def read_walls(root, prefix):
    walls = np.fromfile(root / (prefix + '.walls'), dtype='<f4').reshape(-1, 3)
    assert len(walls) and len(walls) % 36 == 0 and np.isfinite(walls).all()
    return walls


def compare(seed, percent, roots, export):
    name = f'floor-{percent}-rooms14-seed{seed}'
    reference = name + '-dust-devils'
    native = name + '-roughshod'
    table = {}
    manifest = None
    for side, root in roots.items():
        views = json.loads((root / 'views.json').read_text())
        view = next(v for v in views if v['name'] == name)
        if side == 'source':
            manifest = view
            source = read_walls(root, reference)
            expected = np.asarray(read_image(root, reference, '-mask')) > 127
        else:
            assert view == manifest, (side, name, 'camera or floor changed')
        if side in ('linux', 'win'):
            for ext in ('.png', '-mask.png', '.walls'):
                path = reference + ext
                assert (root / path).read_bytes() == (roots['source'] / path).read_bytes(), path
        prefix = reference if side == 'source' else native
        actual = np.asarray(read_image(root, prefix, '-mask')) > 127
        wall = read_walls(root, prefix)
        row = dict(columns=len(wall) // 36, pixels=int(np.count_nonzero(actual != expected)))
        if side == 'before':
            delta = -1 if seed == 424 else 1
            assert len(wall) - len(source) == delta * 36, (side, name, row)
        elif side != 'source':
            assert np.array_equal(wall, source), (side, name, 'wall faces changed')
            assert row['pixels'] < table['before']['pixels'], (side, name, row)
            row['unequal'] = 0
        table[side] = row
        if export:
            image = read_image(root, prefix)
            path = export / f'{seed}-{side}.webp'
            image.save(path, lossless=True, exact=True)
            with Image.open(path) as check:
                assert check.convert('RGB').tobytes() == image.tobytes()
    print(seed, table)
    return table


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('source', 'before', 'linux', 'win'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--export', type=Path, help='Write gallery files to this directory')
    args = vars(parser.parse_args())
    export = args.pop('export')
    if export:
        export.mkdir(exist_ok=True, parents=True)
    data = {str(seed): compare(seed, size, args, export) for seed, size in CASES.items()}
    if export:
        (export / 'measurements.js').write_text('const measures=' + json.dumps(data, indent=2) + ';\n')
