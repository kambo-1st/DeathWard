"""Measure the two actual desktop builds against the same Dust Devils camera."""
import csv
import json
from pathlib import Path
import runpy
import sys

from PIL import Image, ImageFilter
import numpy as np


root, out = map(Path, sys.argv[1:3])
out.mkdir(exist_ok=True, parents=True)
ref = root / 'before-linux'
views = json.loads((ref / 'views.json').read_text())
assert len(views) == 42


def read(folder, key, tag, mask=False):
    with Image.open(folder / (key+'-'+tag+('-mask' if mask else '')+'.png')) as im:
        assert im.size == (1280, 800)
        if mask:
            return np.asarray(im.convert('L')) > 127
        return np.asarray(im.convert('RGB'), dtype=np.int16)


def table(name, rows):
    with (out / name).open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys(), delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def cliffs(os):
    before, after = [root / (p+'-'+os) for p in ('before', 'after')]
    for folder in (before, after):
        assert json.loads((folder / 'views.json').read_text()) == views
    for v in views:
        key = v['name']
        mask = read(ref, key, 'dust-devils', True)
        native = read(before, key, 'roughshod', True)
        assert np.array_equal(native, read(after, key, 'roughshod', True)), key
        both = mask & native
        # The same interior as scripts/canyon-cliff-metrics.py. Also report
        # the full intersection and internal edges selected by Dust Devils.
        interior = np.asarray(Image.fromarray(both.astype('uint8')).filter(ImageFilter.MinFilter(7))) > 0
        source = read(ref, key, 'dust-devils')
        grey = Image.fromarray(source.astype('uint8')).convert('L')
        gradient = (np.array(grey.filter(ImageFilter.MaxFilter(3)), dtype=np.int16)
                    - np.asarray(grey.filter(ImageFilter.MinFilter(3))))
        edges = interior & (gradient > 24)
        row = dict(name=key, silhouette_pixels=int((mask ^ native).sum()),
                   overlap=round(both.sum() / (mask | native).sum(), 9))
        for tag, folder in [('before', before), ('after', after)]:
            delta = abs(source - read(folder, key, 'roughshod'))
            for field, selected in [('all', both), ('inside', interior), ('edge', edges)]:
                row[field+'_pixels'] = int(selected.sum())
                row[field+'_'+tag] = round(float(delta[selected].mean()), 6)
            row['over8_'+tag] = int(((delta.max(axis=2) > 8) & interior).sum())
        yield row


def characters(os, camp=False):
    capture = runpy.run_path(str(Path(__file__).resolve().parents[4] /
                                 'scripts/canyon-visibility-report.py'))['capture']
    groups = ('camera',) if camp else ('camera', 'visibility', 'span', 'underpass')
    for group in groups:
        donor = root / 'base-linux' / group
        poses = 'camp-player.json' if camp else 'donor.json'
        for v in json.loads((donor / poses).read_text()):
            key = v['name']
            row = dict(group=group, name=key)
            masks = []
            for label, folder, kind in [('source', donor, 'source'),
                                        ('before', root / ('base-'+os) / group, 'roughshod'),
                                        ('after', root / ('new-'+os) / group, 'roughshod')]:
                _, _, metric = capture(folder, key, kind, not camp and v['alpha'] < 1)
                row[label+'_body'] = metric['body']
                row[label+'_gap'] = metric['gap']
                if label != 'source':
                    masks.append((folder / (key+'-roughshod-mask.png')).read_bytes())
            assert masks[0] == masks[1], key
            yield row


def summary(rows, os):
    for group in ('all', 'inside', 'edge'):
        def weighted(tag):
            count = group+'_pixels'
            return round(sum(r[group+'_'+tag]*r[count] for r in rows) / sum(r[count] for r in rows), 6)
        better = sum(r[group+'_after'] < r[group+'_before'] for r in rows)
        print(os, group, weighted('before'), weighted('after'), 'improved', better, '/', len(rows), flush=True)
    print(os, 'over8', *[sum(r['over8_'+tag] for r in rows) for tag in ('before', 'after')], flush=True)


if __name__ == '__main__':
    for os in sys.argv[3:] or ['win', 'linux']:
        rows = list(cliffs(os))
        summary(rows, os)
        table(os+'-rock.tsv', rows)
        poses = list(characters(os))
        assert len(poses) == 42
        table(os+'-poses.tsv', poses)
        camp = list(characters(os, camp=True))
        assert len(camp) == 5
        table(os+'-camp.tsv', camp)
        for tag in ['before', 'after']:
            opposite = [v['name'] for v in poses if v['source_gap']*v[tag+'_gap'] < 0]
            print(os, tag, 'reversed brightness', ', '.join(opposite), flush=True)
