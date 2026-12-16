"""Measure four-sample dry rock coverage and paired ground controls."""
import csv
import json
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageFilter

root, out = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
reference = root / 'reference'
views = json.loads((reference / 'views.json').read_text())
assert len(views) == len({v['name'] for v in views}) == 42


def read(folder, name, suffix=''):
    label = 'dust-devils' if folder == reference else 'roughshod'
    with Image.open(folder / (name+'-'+label+suffix+'.png')) as im:
        assert im.size == (1280, 800)
        if suffix in ('-coverage','-uncut'):
            # 127 and 128 are equally valid quantizations of 2/4.
            levels = np.asarray(im.convert('L')).astype('int16')
            counts = np.rint(levels/63.75).astype('int16')
            assert np.max(abs(levels-63.75*counts)) <= .51
            return counts
        if suffix == '-mask':
            return im.convert('L')
        return np.asarray(im.convert('RGB'), dtype='int16')


def compare(platform):
    native = root / ('result-'+platform)
    assert json.loads((native/'views.json').read_text()) == views
    for v in views:
        name = v['name']
        mask = read(reference, name, '-mask')
        band = (np.asarray(mask.filter(ImageFilter.MaxFilter(3))) !=
                np.asarray(mask.filter(ImageFilter.MinFilter(3))))
        a, b = [read(folder, name, '-coverage') for folder in (reference, native)]
        delta = abs(a-b)
        union = np.maximum(a,b).sum()
        assert union > 0 and np.any((a>0)&(a<4)) and np.any((b>0)&(b<4))
        row = dict(name=name, union=union, different=delta.sum(),
                   overlap=round(1-delta.sum()/union, 9), native_minus_source=(b-a).sum(),
                   **{'delta'+str(n):np.count_nonzero(delta==n) for n in range(1,5)},
                   band=band.sum(), changed_in_band=np.count_nonzero(delta[band]),
                   changed_outside=np.count_nonzero(delta[~band]))
        for field, suffix in [('normal',''),('stone','-stone')]:
            diff = abs(read(reference,name,suffix)[band]-read(native,name,suffix)[band])
            row[field] = round(diff.mean(), 6)
            equal = delta[band] == 0
            row[field+'_equal_count'] = round(diff[equal].mean(), 6)
            row[field+'_changed_count'] = round(diff[~equal].mean(), 6)
        row['original_triangles'] = '-'
        if not v['elevated']:
            row['original_triangles'] = abs(a-read(native,name,'-uncut')).sum()
        yield row


for os in sys.argv[3:] or ('win','linux'):
    rows = list(compare(os))
    with (out / (os+'.tsv')).open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys(), delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    with (Path(__file__).parent.parent/'relief'/(os+'-rock.tsv')).open() as stream:
        previous = list(csv.DictReader(stream,delimiter='\t'))
    assert [r['name'] for r in previous] == [r['name'] for r in rows]
    print('largest change to normal band from Relief',max(abs(float(p['border_after'])-r['normal']) for p,r in zip(previous,rows)))
    controls = [r for r in rows if r['original_triangles']!='-']
    assert len(controls)==5
    print('five dry basins, normal / original triangles',*(sum(r[k] for r in controls) for k in ('different','original_triangles')))
    def total(field):
        return sum(row[field] for row in rows)
    print(os, {k:total(k) for k in list(rows[0])[1:12] if k!='overlap'})
    print('coverage overlap',1-total('different')/total('union'), 'minimum',min((r['overlap'],r['name']) for r in rows))
    for k in ['','_equal_count','_changed_count']:
        w = [r['band'] if not k else r['changed_in_band'] if k=='_changed_count' else
             r['band']-r['changed_in_band'] for r in rows]
        print('band'+k, sum(w), *(round(np.average([r[f+k] for r in rows], weights=w),6)
                                 for f in ('normal','stone')))
    print('smaller with neutral floor',sum(r['stone'] < r['normal'] for r in rows))
    print('largest remaining difference',max((r['stone'],r['name']) for r in rows))
