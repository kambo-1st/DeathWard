"""Measure expedition actors against fitted Dust Devils poses and the previous build."""
from pathlib import Path
import csv
import json
import runpy
import sys

import numpy as np
from PIL import Image, ImageChops

here = Path(__file__).resolve().parent
capture = runpy.run_path(str(here.parents[3]/'scripts/canyon-visibility-report.py'))['capture']
main = dict(pursuit=8, span=8, underpass=10, visibility=16)
extra = {'outlaw':20, 'outlaw-second':20, 'firelight':10}
controls = {'hit','poison','champion'}


def read(folder, key):
    return json.loads((folder/(key+'.json')).read_text())


def edge_contrast(rgb, mask):
    """Measure the brightness step along the visible outline in both axes.

    Sample one pixel past the boundary pixels on either side. Require two
    continuous pixels of actor and two of background to exclude thin slivers.
    """
    luma = rgb @ [.2126,.7152,.0722]
    samples = []
    for light, inside in [(luma,mask), (luma.T,mask.T)]:
        edges = ((inside[:,1:-2] != inside[:,2:-1]) &
                 (inside[:,:-3] == inside[:,1:-2]) & (inside[:,2:-1] == inside[:,3:]))
        samples.append(np.abs(light[:,:-3]-light[:,3:])[edges])
    return round(float(np.concatenate(samples).mean()),3)


def group_rows(root, os, group, count):
    # Both Western rigs correspond to Dust Devils' single role 1.
    browser = root/'people-browser'/('outlaw' if group == 'outlaw-second' else group)
    source = browser/'survey'
    before = root/('base-'+os)/group
    after = root/('people-'+os)/group
    poses = read(after, 'actors')
    refs = read(source, 'donor')
    assert read(before, 'actors') == poses
    assert read(before, 'floor') == read(after, 'floor') == read(browser, 'floor')
    assert len(poses) == len(refs) == count
    for actual, ref, spec in zip(poses, refs, read(browser,'actors'), strict=True):
        name = ref['name']
        assert (name, ref['role']) == (actual['name'], actual['role'])
        for key in ('x','z','playerX','playerZ','deck','yaw','moving'):
            assert actual.get(key) == spec.get(key), (name, key)
        assert abs(actual['floor'] - ref['floor']) < .00005
        assert max(abs(p-q) for p,q in zip(ref['feet'],actual['feet'])) < .003
        for suffix in ('mask','turn'):
            key = name+'-roughshod-'+suffix+'.png'
            assert (before/key).read_bytes() == (after/key).read_bytes(), (group,name,key)
        for away in ([False,True] if group == 'firelight' else [False]):
            row = dict(group=group, name=name, fire_off=int(away))
            crops = []
            for label,folder in [('source',source), ('before',before), ('after',after)]:
                kind = 'source' if label=='source' else 'roughshod'
                image, box, stats = capture(folder, name, kind, ref['alpha'] < 1, away=away)
                crop = image.crop(box)
                if label != 'source':
                    crops.append(crop)
                with Image.open(folder/(name+'-'+kind+'-mask.png')) as mask:
                    inside = np.asarray(mask.convert('L').crop(box)) >= 128
                y,x = np.where(inside)
                part = (y-y.min()+.5)/(y.max()-y.min()+1)
                rgb = np.asarray(crop)[y,x]
                row[label+'_edge'] = edge_contrast(np.asarray(crop),inside)
                for field in ('body','surround','gap'):
                    row[label+'_'+field] = stats[field]
                for band,selected in [('top',part<.25), ('middle',(part>=.25)&(part<.65)), ('bottom',part>=.65)]:
                    row[label+'_'+band] = round(float(rgb[selected].mean(axis=0) @ [.2126,.7152,.0722]),3)
            row['changed'] = int(bool(ImageChops.difference(*crops).getbbox()))
            expected = not (name.startswith('bee-') or name in controls)
            assert bool(row['changed']) == expected, (group,name,away)
            yield row


def summarize(what, rows):
    print(what, len(rows), 'samples,', sum(r['changed'] for r in rows), 'changed')
    for stage in ['before','after']:
        def error(field):
            return round(float(np.mean([abs(r[stage+'_'+field]-r['source_'+field]) for r in rows])),3)
        print(stage, 'mean absolute errors', {f:error(f) for f in ('body','gap','edge','top','middle','bottom')})
        print('Opposite signs', [r['name'] for r in rows if r[stage+'_gap']*r['source_gap']<0])


def original_layout(os, rows):
    with (here.parent/'projection'/'characters.tsv').open() as fp:
        original = list(csv.DictReader(fp, delimiter='\t'))
    for r,old in zip(rows,original,strict=True):
        assert r['name']==old['name'] and r['group']==old['group']
        assert r['source_gap']==float(old['fitted_gap']) and r['before_gap']==float(old[os+'_gap'])
    for build in ('before','after'):
        values = np.array([r[build+'_gap'] for r in rows])
        target = np.array([float(r['original_gap']) for r in original])
        print(build, 'original layout, mean absolute gap error', round(float(abs(values-target).mean()),3),
              'opposite signs', [rows[i]['name'] for i in np.flatnonzero(values*target<0)])


def compare(root, os):
    rows = [r for g,n in {**main,**extra}.items() for r in group_rows(root,os,g,n)]
    assert len(rows)==102
    with (here/(os+'-measurements.tsv')).open('w',newline='') as fp:
        table = csv.DictWriter(fp, fieldnames=rows[0].keys(),delimiter='\t',lineterminator='\n')
        table.writeheader()
        table.writerows(rows)
    print(os, '92 poses and 10 repeated with the campfire out')
    expedition = [r for r in rows if r['group'] in main]
    original_layout(os, expedition)
    summarize('Expedition', expedition)
    summarize('Expedition outlaws', [r for r in rows if r['changed'] and r['group'] in main])
    summarize('Additional outlaws', [r for r in rows if r['changed'] and r['group'] in extra])
    summarize('All affected samples', [r for r in rows if r['changed']])
    for group in extra:
        summarize(group, [r for r in rows if r['group']==group and r['changed']])


if __name__ == '__main__':
    compare(Path(sys.argv[1]),sys.argv[2])
