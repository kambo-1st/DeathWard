"""Measure the source bridge footprint and the character in matched, unscaled captures."""
from pathlib import Path
import csv
import json
import runpy
import sys

import numpy as np
from PIL import Image

capture = runpy.run_path(str(Path(__file__).resolve().parents[4] /
                              'scripts/canyon-visibility-report.py'))['capture']


def pixels(path):
    with Image.open(path) as im:
        assert im.size == (1280, 800)
        return np.array(im.convert('RGB'), dtype=np.int16)


def index(directory, name):
    return {p['name']: p for p in json.loads((directory / (name + '.json')).read_text())}


def record(root, dest, platform, group):
    walk = group == 'underpass'
    key = 'camera' if group == 'camera' else 'actors'
    ref = root / ('after-linux' if walk else 'before-linux') / group
    names = index(ref, 'donor')
    new = root / ('after-' + platform) / group
    old = root / ('before-' + platform) / group
    data = index(new, key)
    assert data.keys() == names.keys()
    if not walk:
        assert data == index(old, key)
    else:
        assert [v['alpha'] for v in names.values()] == [1] + [.19] * 8 + [1]
    for name, pose in names.items():
        assert np.linalg.norm(np.subtract(data[name]['feet'], pose['feet'])) < .003
        assert abs(data[name]['floor'] - pose['floor']) < .00005
        faded = pose['alpha'] < 1
        assert pose['alpha'] == (.19 if faded else 1) and pose['depthWrite'] != faded
        row = dict(platform=platform, group=group, name=name, opacity=pose['alpha'])
        if not walk:
            assert np.array_equal(pixels(old / (name + '-roughshod-mask.png')),
                                  pixels(new / (name + '-roughshod-mask.png')))
            before = pixels(old / (name + '-roughshod.png'))
            after = pixels(new / (name + '-roughshod.png'))
            # The live FPS display is in the top 24 rows.
            change = np.abs(before[24:] - after[24:]).max(2)
            row.update(max_change=change.max(), changed_over_two=int((change > 2).sum()))
            if not faded:
                assert change.max() <= 2, row
                yield row
                continue
            # At ffc1a9f the original scene drawn after an opaque approach
            # and from a fresh camera beneath the bridge differs at the deck.
            # Choose the mask from these two source frames alone.
            target = pixels(ref / (name + '-source-under.png'))
            approach = pixels(ref / (name + '-source.png'))
            mask = np.abs(approach - target).max(2) > 2
            mask[:24] = False
            count = int(mask.sum())
            assert 20000 < count < 90000, (name, count)
            row['source_pixels'] = count
            for tag, image in [('before', before), ('after', after)]:
                row[tag + '_mae'] = round(float(np.abs(image[mask] - target[mask]).mean()), 4)
        x, y = map(round, pose['feet'])
        box = x - 184, y - 146, x + 184, y + 94
        for tag, folder in [('source', ref), ('before', old), ('after', new)]:
            if walk and tag == 'before':
                continue
            engine = 'source' if tag == 'source' else 'roughshod'
            frame, _, m = capture(folder, name, engine, faded)
            for field in ('body', 'surround', 'gap'):
                row[tag + '_' + field] = m[field]
            if tag == 'source' and platform == 'win':
                continue
            view = frame.crop(box)
            path = dest / (name + '-' + ('source' if tag == 'source' else platform + '-' + tag) + '.webp')
            view.save(path, lossless=True, method=5)
            with Image.open(path) as check:
                assert check.convert('RGB').tobytes() == view.tobytes()
        print(name, platform, row.get('before_mae'), row.get('after_mae'),
              row['source_gap'], row.get('before_gap'), row['after_gap'], flush=True)
        yield row


def main(root, dest):
    dest.mkdir(parents=True, exist_ok=True)
    records = [r for p in ('linux', 'win') for g in ('camera', 'visibility', 'span', 'underpass')
               for r in record(root, dest, p, g)]
    assert len(records) == 84
    with (dest / 'frames.tsv').open('w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=dict.fromkeys(k for row in records for k in row),
                                restval='NA', delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(records)


if __name__ == '__main__':
    main(*map(Path, sys.argv[1:]))
