"""Measure unchanged 1280 × 800 views against the main.js ground box."""
import csv
import json
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

root, out = map(Path, sys.argv[1:3])
software = '--software' in sys.argv
source = 'software' if software else 'source'
out.mkdir(exist_ok=True, parents=True)
views = json.loads((root/source/'views.json').read_text())
assert len(views) == len({v['name'] for v in views}) == 42


def load(folder, name, suffix=''):
    label = 'dust-devils' if folder == source else 'roughshod'
    with Image.open(root/folder/f'{name}-{label}{suffix}.png') as im:
        assert im.size == (1280, 800)
        if suffix == '-mask':
            return im.convert('L')
        if suffix == '-coverage':
            raw = np.asarray(im.convert('L'), dtype=np.int16)
            if folder == 'software':
                assert np.isin(raw, [0, 64, 127, 128, 191, 255]).all()
                return np.rint(raw/63.75)/2
            assert np.isin(raw, [0, 127, 128, 255]).all()
            return (raw + 64)//127
        return np.asarray(im.convert('RGB'), dtype=np.int16)


def compare(os):
    for phase in ('before', 'result'):
        assert json.loads((root/f'{phase}-{os}'/'views.json').read_text()) == views
    for v in views:
        name = v['name']
        mask = load(source, name, '-mask')
        edge = np.asarray(mask.filter(ImageFilter.MaxFilter(3))) != np.asarray(mask.filter(ImageFilter.MinFilter(3)))
        interior = np.asarray(mask.filter(ImageFilter.MinFilter(7))) > 0
        assert edge.any() and interior.any()
        reference = load(source, name, '-coverage')
        row = dict(name=name, edge=edge.sum(), interior=interior.sum())
        for phase in ('before', 'result'):
            sample = load(phase+'-'+os, name, '-coverage')
            diff = abs(reference - sample)
            row[phase+'_pixels'] = np.count_nonzero(diff)
            row[phase+'_full_changes'] = np.count_nonzero(diff == 2)
            row[phase+'_samples'] = diff.sum()
            row[phase+'_union'] = np.maximum(reference, sample).sum()
        for suffix in ('', '-stone'):
            rgb = load(source, name, suffix)
            for phase in ('before', 'result'):
                error = abs(load(phase+'-'+os, name, suffix) - rgb)
                row[phase+('_stone' if suffix else '_normal')] = round(error[edge].mean(), 6)
                if not suffix:
                    row[phase+'_interior'] = round(error[interior].mean(), 6)
        yield row


failed = []
for os in ('win', 'linux'):
    rows = list(compare(os))
    with (out / (os+'.tsv')).open('w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=rows[0].keys(), delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)

    def total(key):
        return sum(row[key] for row in rows)

    print(os, len(rows), 'views')
    for phase in ('before_', 'result_'):
        print(phase, total(phase+'pixels'), 'pixels,', total(phase+'full_changes'), 'complete switches,',
              round(100*(1-total(phase+'samples')/total(phase+'union')), 8), '% coverage overlap')
    print('Maximum remaining', max((r['result_pixels'], r['name']) for r in rows))
    for k in ('pixels', 'normal', 'stone', 'interior'):
        weight = 'interior' if k == 'interior' else 'edge'
        delta = [r['result_'+k] - r['before_'+k] for r in rows]
        print(k, *([] if k == 'pixels' else
                   [round(sum(r[weight]*r[p+k] for r in rows)/total(weight),6) for p in ('before_', 'result_')]),
              'improved', sum(d<0 for d in delta), 'worse', sum(d>0 for d in delta))
    for r in rows:
        if r['result_full_changes'] or r['result_pixels'] >= r['before_pixels']:
            failed.append(os+'/'+r['name'])
if failed:
    sys.exit('Complete switches or no improvement in '+', '.join(failed))
