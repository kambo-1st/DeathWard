"""Measure the source, Quill and Spurs in the same camera at each actor pose."""
import argparse
import csv
import json
from pathlib import Path
import runpy
import numpy as np
from PIL import Image, ImageChops

here = Path(__file__).resolve().parent
capture = runpy.run_path(str(here.parents[3] / 'scripts/canyon-visibility-report.py'))['capture']
groups = ['pursuit', 'span', 'underpass', 'visibility']
controls = {'hit', 'poison', 'champion'}
primary = {
    'pursuit': {'lower', 'stride', 'descent', 'last'},
    'span': {'west-end', 'east-span', 'top-mark', 'low-mark'},
}


def should_change(group, name):
    if group in primary:
        return name in primary[group]
    return (group == 'underpass' or name.startswith('coat-') or
            (group == 'outlaw' and name not in controls))


def read(p):
    return json.loads(p.read_text())


def sample(folder, name, engine, faded):
    frame, crop, data = capture(folder, name, engine, faded)
    with Image.open(folder/f'{name}-{engine}-mask.png') as mask:
        y, x = np.where(np.array(mask.convert('L').crop(crop)) >= 128)
    fraction = (y-y.min()+.5)/(y.max()-y.min()+1)
    coat = (fraction >= .25) & (fraction < .65)
    rgb = np.asarray(frame.crop(crop))[y[coat], x[coat]].mean(axis=0)
    return frame.crop(crop), dict(body=data['body'], gap=data['gap'], **dict(zip('rgb', rgb.round(3))))


def inspect(root, os, scene, group, fitted):
    original = root/'base-linux'/('outlaw' if group == 'outlaw-second' else group)
    old = root/(('floor-' if scene else 'base-')+os)/group
    new = root/(('new-floor-' if scene else 'new-')+os)/group
    ref = root/'new-floor-linux'/group/'survey' if fitted else original
    views = read(ref/'donor.json')
    actual = read(new/'actors.json')
    assert read(old/'actors.json') == actual and len(views) == len(actual)
    if fitted:
        assert views == read(original/'donor.json'), (group, 'reference poses')
        assert read(new/'floor.json') == read(ref.parent/'floor.json'), (group, 'reference terrain')
    if scene:
        layouts = [read(folder/'floor.json') for folder in (old, new)]
        assert layouts[0]['survey'] == layouts[1]['survey']
    for v, pose in zip(views, actual):
        name = v['name']
        assert pose['name'] == name and v['role'] == pose['role']
        assert max(abs(x-y) for x,y in zip(v['feet'], pose['feet'])) < .003
        assert abs(v['floor'] - pose['floor']) < .00005
        for suffix in ('mask', 'turn'):
            key = name+'-roughshod-'+suffix+'.png'
            assert (old/key).read_bytes() == (new/key).read_bytes(), (name,suffix)
            if fitted:
                key = name+'-source-'+suffix+'.png'
                assert (original/key).read_bytes() == (ref/key).read_bytes(), (name,suffix)
        row = dict(group=group, name=name)
        images = []
        for tag, folder, kind in [('source',ref,'source'), ('before',old,'roughshod'), ('after',new,'roughshod')]:
            img, stats = sample(folder, name, kind, v['alpha'] < 1)
            row.update({tag+'_'+key:value for key,value in stats.items()})
            if kind=='roughshod':
                images.append(img)
        row['changed'] = int(bool(ImageChops.difference(*images).getbbox()))
        assert row['changed'] == should_change(group, name), (name, group, row)
        yield row


def report(rows, tag):
    def average(f):
        return round(float(np.mean([f(r) for r in rows])),3)
    print(tag, len(rows),'poses',sum(r['changed'] for r in rows),'changed')
    for build in ('before','after'):
        print(build, 'body', average(lambda r: abs(r[build+'_body'] - r['source_body'])),
              'mid RGB', average(lambda r: np.mean([abs(r[build+'_'+c] - r['source_'+c]) for c in 'rgb'])),
              'gap', average(lambda r: abs(r[build+'_gap'] - r['source_gap'])),
              'reversals', *(r['name'] for r in rows if r['source_gap']*r[build+'_gap'] < 0))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('platform', choices=['linux','win'])
    parser.add_argument('scene', choices=['crossing','floor','survey'])
    parser.add_argument('--groups', nargs='+')
    args=parser.parse_args()
    survey = args.scene=='survey'
    floor = args.scene!='crossing'
    selected = args.groups or groups + ([] if floor else ['outlaw','outlaw-second','firelight'])
    results = []
    for group in selected:
        items = list(inspect(args.root,args.platform,floor,group,survey))
        report(items, group)
        results += items
    report([r for r in results if r['changed']], 'all changed')
    if not args.groups:
        assert len({(r['group'], r['name']) for r in results}) == len(results) == (42 if floor else 92)
        assert sum(r['changed'] for r in results) == (26 if floor else 48)
        with (here/(args.platform+'-'+args.scene+'.tsv')).open('w', newline='') as stream:
            writer=csv.DictWriter(stream,fieldnames=results[0].keys(),delimiter='\t',lineterminator='\n')
            writer.writeheader()
            writer.writerows(results)
