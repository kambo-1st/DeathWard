"""Measure the same 42 expedition poses in Chrome and both native builds."""
from pathlib import Path
import csv
import json
import runpy
import sys

capture = runpy.run_path(str(Path(__file__).resolve().parents[4]/'scripts/canyon-visibility-report.py'))['capture']
root = Path(sys.argv[1])


def read(folder, key):
    return json.loads((folder/(key+'.json')).read_text())


def group_rows(group, count):
    original = root/'people-browser'/group
    folders = {'original':original, 'fitted':original/'survey',
               'linux':root/'people-linux'/group, 'win':root/'people-win'/group}
    reference = read(original, 'donor')
    assert read(folders['fitted'], 'donor') == reference
    assert len(reference) == count
    for os in ('win','linux'):
        assert read(folders[os], 'floor') == read(original, 'floor')
        actors = read(folders[os], 'actors')
        assert len(actors) == len(reference)
        for actual, ref in zip(actors, reference):
            assert (ref['name'],ref['role']) == (actual['name'],actual['role'])
            assert max(abs(p-q) for p,q in zip(ref['feet'],actual['feet'])) < .003
            assert abs(ref['floor'] - actual['floor']) < .00005
    for ref in reference:
        name = ref['name']
        row = dict(group=group, name=name)
        for suffix in ('mask','turn'):
            key = name+'-source-'+suffix+'.png'
            assert (original/key).read_bytes() == (folders['fitted']/key).read_bytes()
        for key,folder in folders.items():
            label = 'roughshod' if key in ('win','linux') else 'source'
            _,_,data = capture(folder, name, label, ref['alpha'] < 1)
            for field in ('body','surround','gap'):
                row[key+'_'+field] = data[field]
        yield row


rows = [r for g,n in [('pursuit',8), ('span',8), ('underpass',10), ('visibility',16)]
        for r in group_rows(g, n)]
assert len(rows) == 42
with Path(sys.argv[2]).open('w', newline='') as stream:
    writer = csv.DictWriter(stream, fieldnames=rows[0].keys(), delimiter='\t', lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
for os in ('win', 'linux'):
    for ref in ('original','fitted'):
        wrong = [r['name'] for r in rows if r[ref+'_gap']*r[os+'_gap'] < 0]
        print(os, ref, len(wrong), 'of', len(rows), wrong)
