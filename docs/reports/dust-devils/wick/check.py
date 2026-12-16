"""Measure deck fixtures separately from the character masks and preserve exact RGB crops."""
import csv
import json
from pathlib import Path
import runpy
import sys

import numpy as np
from PIL import Image

root, out = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
capture = runpy.run_path(str(Path(__file__).resolve().parents[4] /
                              'scripts/canyon-visibility-report.py'))['capture']


def pixels(path):
    with Image.open(path) as im:
        assert im.size == (1280, 800)
        return np.asarray(im.convert('RGB'), dtype=np.int16)


def index(folder, name):
    return {v['name']: v for v in json.loads((folder / name).read_text())}


def rows(group):
    ref = root / 'before-linux' / group
    lamps = index(ref, 'lamps.json')
    poses = index(ref, 'donor.json')
    assert set(lamps) <= set(poses)
    for name, pose in poses.items():
        faded = pose['alpha'] < 1
        source, _, original = capture(ref, name, 'source', faded)
        target = np.asarray(source, dtype=np.int16)
        frames = [target]
        region = np.zeros((800, 1280), dtype=bool)
        count = 0
        if name in lamps:
            meta = lamps[name]
            assert meta['alpha'] == pose['alpha']
            control = pixels(ref / (name+'-source-no-housings.png'))
            frames.append(control)
            # Locate each glass from the original instance matrix. Use the
            # same square at every post, even when the trestle is faded.
            centers = []
            for u, v in meta['centers']:
                x, y = round(u), round(v)
                if x < 8 or x >= 1272 or y < 32 or y >= 792:
                    continue
                # The introductory message covers a post on stairs and west.
                if 352 <= x < 928 and 592 <= y < 668:
                    continue
                centers.append((x, y))
                region[y-8:y+9, x-8:x+9] = True
            region &= np.max(np.abs(target-control), axis=2) > 2
            count = int(region.sum())
            assert count > 0
            x, y = pose['feet']
            px, py = min(centers, key=lambda p: (p[0]-x)**2+(p[1]-y)**2)
            # Keep the lamp in view when the actor is far from the span.
            left = int(np.clip(round(px + np.clip((x-px)/2, -140, 140))-192, 0, 1280-384))
            top = int(np.clip(round(py + np.clip((y-py-55)/2, -74, 74))-112, 0, 800-224))
        for os in ('linux', 'win'):
            row = dict(platform=os, group=group, name=name, opacity=pose['alpha'],
                       samples=count, source_gap=original['gap'])
            masks = []
            for tag in ('before', 'after'):
                folder = root / (tag+'-'+os) / group
                frame, _, m = capture(folder, name, 'roughshod', faded)
                frame = np.array(frame, dtype=np.int16)
                frames.append(frame)
                masks.append(pixels(folder / (name+'-roughshod-mask.png')))
                row[tag+'_body'] = m['body']
                row[tag+'_surround'] = m['surround']
                row[tag+'_gap'] = m['gap']
                row[tag+'_mae'] = round(float(np.abs(target[region]-frame[region]).mean()), 5) if count else 'NA'
            assert np.array_equal(*masks), (name, os)
            # Catch unintended changes outside the lamp including the rest of the scene.
            diff = np.abs(frames[-1]-frames[-2]).max(2)
            diff[:24] = 0
            row['changed_over_two'] = int((diff > 2).sum())
            row['frame_mae'] = round(float(diff[24:].mean()), 6)
            yield row
        if not count:
            continue
        # Six full-resolution, unmodified crops in one lossless file.
        strip = np.vstack([v[top:top+224, left:left+384] for v in frames]).astype(np.uint8)
        file = out / (name+'.webp')
        Image.fromarray(strip).save(file, lossless=True, method=3)
        with Image.open(file) as im:
            assert np.array_equal(strip, np.asarray(im.convert('RGB')))
        spots[name] = [px-left, py-top]


spots = {}
results = [row for group in ('camera', 'visibility', 'underpass', 'span') for row in rows(group)]
assert len(results) == 84 and len(spots) == 21
with (out / 'frames.tsv').open('w', newline='') as stream:
    writer = csv.DictWriter(stream, fieldnames=results[0].keys(), delimiter='\t', lineterminator='\n')
    writer.writeheader()
    writer.writerows(results)
(out / 'lights.js').write_text('const lights = '+json.dumps(spots, indent=2)+';\n')
for os in ('linux', 'win'):
    for opacity in (1, .19):
        cases = [v for v in results if v['samples'] and v['platform'] == os and v['opacity'] == opacity]
        total = sum(v['samples'] for v in cases)
        def mean(k):
            return round(sum(v['samples']*v[k+'_mae'] for v in cases)/total, 4)
        wins = sum(v['after_mae'] < v['before_mae'] for v in cases)
        print(os, opacity, wins, 'improved of', len(cases), 'views', total, 'pixels', mean('before'), mean('after'))
    paths = [v for v in results if v['group'] == 'underpass' and v['platform'] == os]
    print(os, 'same contrast sign on walk', sum(v['source_gap']*v['after_gap'] > 0 for v in paths), '/', len(paths))

# Keep the hard cases visible, even outside the close-up lamp comparison.
# Each row has the same camera and pixel window on all three platforms.
def contrast_sheet(records):
    def reversals(platform, field):
        return [(v['group'], v['name']) for v in records if v['platform'] == platform
                and float(v['source_gap'])*float(v[field]) < 0]

    names = reversals('linux', 'after_gap')
    for platform in ('linux', 'win'):
        assert names == reversals(platform, 'before_gap') == reversals(platform, 'after_gap')
    bands = []
    for group, name in names:
        ref = root / 'before-linux' / group
        pose = index(ref, 'donor.json')[name]
        x, y = map(round, pose['feet'])
        suffix = 'source-under' if pose['alpha'] < 1 else 'source'
        paths = [ref / f'{name}-{suffix}.png'] + [
            root / ('after-'+os) / group / f'{name}-roughshod.png' for os in ('linux', 'win')]
        crops = [pixels(p)[y-144:y+48, x-144:x+144] for p in paths]
        assert all(c.shape == (192, 288, 3) for c in crops)
        bands.append(np.hstack(crops))
    panel = np.vstack(bands).astype(np.uint8)
    file = out / 'contrast.webp'
    Image.fromarray(panel).save(file, lossless=True, method=3)
    with Image.open(file) as im:
        assert np.array_equal(panel, np.asarray(im.convert('RGB')))
    print('Contrast reversals', ', '.join(name for _, name in names))


contrast_sheet(results)
