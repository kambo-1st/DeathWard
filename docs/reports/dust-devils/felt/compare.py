"""Measure both Synty outlaw rigs and archive native captures from the camp test."""
import csv
import json
from pathlib import Path
import runpy
import sys
from statistics import mean

from PIL import Image, ImageChops

out = Path(__file__).resolve().parent
scripts = out.parents[3] / 'scripts'
capture = runpy.run_path(str(scripts/'canyon-visibility-report.py'))['capture']
root = Path(sys.argv[1])
bridge = ('west-span', 'east-end', 'mid-mark', 'beneath')
stairs = ('ascent', 'turn', 'upper', 'return')
controls = ('champion', 'poison', 'hit')
groups = ('camera', 'visibility', 'span', 'underpass', 'pursuit', 'firelight', 'outlaw', 'outlaw-second', 'camp-player')
selected = bridge + stairs + ('coat-lamp', 'pass-5', 'top-mark')


def load(path):
    return json.loads(path.read_text())


def folders(group, os):
    label = 'camera' if group == 'camp-player' else group
    return (root/'base-linux'/('outlaw' if group == 'outlaw-second' else label),
            root/('base-'+os)/label, root/('new-'+os)/label)


def cases(os):
    for group in groups:
        ref, old, new = folders(group, os)
        camp = group == 'camp-player'
        manifest = 'camp-player.json' if camp else 'camera.json' if group == 'camera' else 'actors.json'
        views = load(ref / (manifest if camp else 'donor.json'))
        earlier = os == 'linux' or group != 'outlaw-second'
        actual = load(new / manifest)
        if earlier:
            assert load(old / manifest) == actual, group
        assert [v['name'] for v in actual] == [v['name'] for v in views]
        for v, pose in zip(views, actual):
            key = v['name']
            assert max(abs(x-y) for x, y in zip(v['feet'], pose['feet'])) < .003, key
            row = dict(group=group, name=key)
            windows = []
            for tag, folder, kind in [('source', ref, 'source'), ('before', old, 'roughshod'), ('after', new, 'roughshod')]:
                if tag == 'before' and not earlier:
                    row.update(before_body='', before_gap='')
                    continue
                frame, box, metric = capture(folder, key, kind, not camp and v['alpha'] < 1)
                # Player cameras include other outlaws and a live FPS counter.
                # Compare the same eight-pixel margin used by the contrast test.
                if tag != 'source':
                    windows.append(frame.crop(box))
                row[tag+'_body'] = metric['body']
                row[tag+'_gap'] = metric['gap']
            if earlier:
                filename = key+'-roughshod'
                mask = filename+'-mask.png'
                assert (old/mask).read_bytes() == (new/mask).read_bytes(), key
                row['changed'] = int(bool(ImageChops.difference(*windows).getbbox()))
                expected = key in stairs + bridge or (group == 'outlaw-second' and key not in controls)
                assert bool(row['changed']) == expected, (os, group, key, row['changed'])
            else:
                row['changed'] = 'n/a'
            yield row


def measure(os):
    rows = list(cases(os))
    assert len(rows) == 105
    with (out/(os+'-poses.tsv')).open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys(), delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    poses = rows[:42]
    assert poses[-1]['name'] == 'pass-9'
    for tag in ('before', 'after'):
        reversed_gap = [r['name'] for r in poses if r['source_gap']*r[tag+'_gap'] < 0]
        print(os, tag, 'reversed in', len(reversed_gap), 'of 42', *reversed_gap)
    for group, subset in [('survey', poses), ('bridge', [r for r in rows if r['name'] in bridge]),
                          ('stairs', [r for r in rows if r['name'] in stairs]),
                          ('turns', [r for r in rows if r['group']=='outlaw-second' and r['name'][:4] in ('idle','walk')])]:
        for field in ('body', 'gap'):
            errors = [round(mean(abs(r['source_'+field]-r[tag+'_'+field]) for r in subset), 3)
                      for tag in ('before', 'after') if subset[0][tag+'_body'] != '']
            print(os, group, len(subset), field, *errors)
    print(os, 'unchanged RGB', sum(r['changed']==0 for r in rows), 'unchanged masks', sum(r['changed']!='' for r in rows))
    return {r['name']: r for r in rows if r['name'] in selected}


def strip(paths, box, name):
    crops = Image.new('RGB',(box[2]-box[0], (box[3]-box[1])*len(paths)))
    for i, path in enumerate(paths):
        with Image.open(path) as frame:
            assert frame.size == (1280,800)
            crops.paste(frame.crop(box), (0,i*(box[3]-box[1])))
    dest = out / (name+'.webp')
    crops.save(dest, lossless=True, method=3)
    with Image.open(dest) as saved:
        assert not ImageChops.difference(crops, saved.convert('RGB')).getbbox()


if __name__ == '__main__':
    runpy.run_path(str(scripts/'canyon-outlaw-report.py'))['swatch'](sys.argv[2])
    systems = ('win', 'linux')
    results = {os:measure(os) for os in systems}
    data = {}
    for key in selected:
        group = results['win'][key]['group']
        ref = folders(group, 'win')[0]
        pose = next(r for r in load(ref/'donor.json') if r['name']==key)
        paths = [ref / (key+('-source-under.png' if pose['alpha']<1 else '-source.png'))]
        paths += [folder/(key+'-roughshod.png') for os in systems for folder in folders(group, os)[1:]]
        x, y = map(round, pose['feet'])
        strip(paths, (x-192,y-168,x+192,y+72), key)
        data[key] = {os:[results[os][key][tag+'_gap'] for tag in ('before','after')] for os in systems}
        data[key]['reference'] = results['win'][key]['source_gap']
    (out/'values.js').write_text('const values = '+json.dumps(data, indent=2)+';\n')
    for os in systems:
        strip([root/('new-'+os)/'camp'/(state+'-roughshod.png') for state in ('wagon','spent')],
              (320,200,960,600),os+'-camp')
