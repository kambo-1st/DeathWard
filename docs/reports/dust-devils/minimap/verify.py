"""Compare public map crops from both desktop drivers, including the previous renderer."""
import argparse
import json
from pathlib import Path
import shutil
import numpy as np
from PIL import Image


def check(ok, detail):
    if not ok:
        raise SystemExit(detail)


def read(path):
    with Image.open(path) as image:
        return np.array(image.convert('RGB'), dtype=np.float32)


def compare(reference, rendered, background):
    level = np.array((247, 182, 111) if background == 'sand' else (60, 28, 40))
    a, b = [np.abs(rgb - level).max(axis=2) > 12 for rgb in (reference, rendered)]
    delta = np.abs(reference - rendered)
    return [float(delta[a | b].mean()), float((a & b).sum() / (a | b).sum()), float(delta.mean())]


def passes(row):
    return row[0] < 8 and row[1] > .9 and row[2] < .8


def summary(title, pairs):
    for i, label in enumerate(('previous', 'current')):
        data = np.array([pair[i] for pair in pairs])
        failed = sum(not passes(row) for row in data)
        print(f'{title} {label} · {len(data)} comparisons, {failed} outside limits, '
              f'mean ink error {np.mean(data[:, 0]):.6f}, max {np.max(data[:, 0]):.6f}, '
              f'min overlap {np.min(data[:, 1]):.6%}, mean crop error {np.mean(data[:, 2]):.6f}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('linux', type=Path)
    parser.add_argument('windows', type=Path)
    parser.add_argument('previous_range', type=Path)
    parser.add_argument('--publish', action='store_true', help='Refresh local comparison images and measurements')
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    records, images = {}, []
    groups = [
        ('range-map', args.previous_range, 192),
        ('map', here.parent / 'routes', 20),
    ]
    for name, previous, count in groups:
        left, right = args.linux / name, args.windows / name
        stats = [json.loads((root / 'metrics.json').read_text()) for root in (left, right)]
        check(stats[0]['ink'] == stats[1]['ink'], f'{name} desktop metrics differ')
        samples = {}
        for case, backdrop, *metrics in stats[0]['ink']:
            key = case + '-' + backdrop
            check(key not in samples, key + ' duplicate')
            if name == 'range-map':
                # The reference comparison may use an older renderer only if
                # every input including visibility and trail coordinates agrees.
                check((left / (case + '.json')).read_bytes() == (previous / (case + '.json')).read_bytes(),
                      key + ' changed inputs')
            frames = []
            for side in ('source', 'roughshod'):
                base = key + '-' + side + '.png'
                image = read(left / base)
                check(np.array_equal(image, read(right / base)), key + ' ' + side + ' desktop difference')
                frames.append(image)
                if name == 'range-map':
                    images.append((left / base, base))
            old = previous / (key + '-roughshod.png')
            if name == 'range-map':
                images.append((old, key + '-previous.png'))
            else:
                check(np.array_equal(read(previous / (key + '-source.png')), frames[0]), key + ' source changed')
            measured = compare(*frames, backdrop)
            check(measured == metrics, key + ' stale metrics')
            check(passes(measured), key + ' outside comparison limits')
            samples[key] = [compare(frames[0], read(old), backdrop), measured]
        check(len(samples) == count, name + ' missing comparisons')
        summary(name, list(samples.values()))
        if name == 'range-map':
            records = samples

    if args.publish:
        target = here / 'views'
        target.mkdir(exist_ok=True)
        for source, file_name in images:
            shutil.copyfile(source, target / file_name)
        data = 'const measurements=' + json.dumps(records, separators=(',', ':')) + ';\n'
        (here / 'measurements.js').write_text(data)
    print('PASS 212 matching desktop pairs and previous-renderer comparisons')


if __name__ == '__main__':
    main()
