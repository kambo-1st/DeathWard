"""Audit captured stair walks against the last build and save lossless viewer samples."""
import argparse
import csv
import json
from pathlib import Path
from PIL import Image

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('root', type=Path)
parser.add_argument('--publish', action='store_true')
args = parser.parse_args()
root = args.root
report = Path(__file__).parent
records = {}
runs = ['0-up-0', '0-down-0', '2-up-0', '2-down-0']
slides = ['0-up-2', '2-up-2', '0-up-2-right', '1-down-3-right']
turns = ['0-up-2-right-10', '1-down-3-right-69']


def measure(system, stem):
    with open(root / system / (stem + '.tsv')) as stream:
        samples = list(csv.DictReader(stream, delimiter='\t'))
    paths = {}
    for sample in samples:
        a = {k:float(v) for k,v in sample.items()}
        sign = 'up' if a['sign'] == 1 else 'down'
        side = {1:'-right', -1:'-left', 0:''}[a.get('side', 0)]
        name = f"{int(a['route'])}-{sign}-{int(a['input'])}{side}"
        path = paths.setdefault(name, [])
        assert a['tick'] == len(path), name
        path.append(a)
    assert (len(samples), len(paths)) == ((2900, 40) if stem == 'treads' else (2272, 32))
    records.setdefault(system, {}).update(paths)
    changes = [abs(b['lift'] - a['lift']) for p in paths.values() for a,b in zip(p,p[1:])]
    overlap = [-a['gap'] for p in paths.values() for a in p if a['gap'] < 10]
    pose_error = 0
    if system != 'before':
        for name, path in paths.items():
            previous = records['before'][name]
            assert len(previous) == len(path)
            for a,b in zip(previous,path):
                pose_error = max(pose_error, max(abs(a[k]-v) for k,v in b.items() if k not in ('lift','gap')))
        assert pose_error < .0001 and max(overlap) < .001 and max(changes) < .3
    return [system, stem, len(paths), len(samples), len(overlap), sum(g > .001 for g in overlap),
            round(max(overlap), 8), round(max(changes), 7), round(pose_error, 8)]


rows = [['Build', 'Paths', 'Trips', 'Poses', 'Poses above boards', 'Overlaps above 0.001',
         'Deepest overlap', 'Largest lift change', 'Largest absolute motion or timing difference']]
for system in ('before', 'linux', 'win'):
    for series in ('treads', 'diagonal'):
        rows.append(measure(system, series))
for row in rows:
    print(*row, sep='\t')


def crop(file):
    with Image.open(file) as frame:
        assert frame.size == (1280, 800)
        return frame.crop((512, 300, 768, 492)).convert('RGB')


def strip(name, cells):
    out = Image.new('RGB', (256*len(cells[0]), 192*len(cells)))
    for i, row in enumerate(cells):
        for j, frame in enumerate(row):
            out.paste(frame, (256*j, 192*i))
    if args.publish:
        out.save(report / (name+'.webp'), lossless=True, exact=True)
    with Image.open(report / (name+'.webp')) as frame:
        assert frame.convert('RGB').tobytes() == out.tobytes()


info = {}
for path in runs + slides:
    indices = ([10,14,39,64,69,73] if path in runs else
               list(range(60,72) if 'down' in path else range(3,15)))
    frames = []
    summary = []
    for tick in indices:
        sample = path+'-'+str(tick)
        frames.append([crop(root / s / (sample+'.png')) for s in ('linux','win','before')]
                      + [crop(root / 'before' / (sample+'-source.png'))])
        summary.append([tick]+[records[s][path][tick]['gap'] for s in ('linux','win','before')])
    info[path] = summary
    strip(path, frames)
for sample in turns:
    frames = []
    for angle in range(4):
        suffix = '-turn'+str(angle) if angle else ''
        frames.append([crop(root / s / (sample+suffix+'.png')) for s in ('linux','win')])
    strip(sample+'-turns', frames)
    for system in range(2):
        assert len({frame[system].tobytes() for frame in frames}) == 4
if args.publish:
    with open(report / 'measurements.tsv','w',newline='') as stream:
        csv.writer(stream, delimiter='\t', lineterminator='\n').writerows(rows)
    (report / 'views.js').write_text('const samples = '+json.dumps(info, separators=(',',':'))+';\n')
print('PASS 72 sets of four matched crops and two sets of four camera headings on both desktops')
