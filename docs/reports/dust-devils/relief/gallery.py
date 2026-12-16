"""Pack the same cliff windows used for Prism and additional ground boundaries."""
import csv
import json
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageChops, ImageFilter

root = Path(sys.argv[1])
out = Path(sys.argv[2])
reference = root / 'before-linux'
prism = Path(__file__).resolve().parents[1] / 'prism'
original = json.loads((prism / 'values.js').read_text().split(' = ',1)[1].strip().rstrip(';'))
measurements = {}
for os in ('win', 'linux'):
    with (out / (os+'-rock.tsv')).open() as stream:
        measurements[os] = {r['name']: r for r in csv.DictReader(stream, delimiter='\t')}
    assert len(measurements[os]) == 42


def boundary(name):
    with Image.open(reference / (name+'-dust-devils-mask.png')) as im:
        mask = im.convert('L')
    edge = (np.array(mask.filter(ImageFilter.MaxFilter(3))) !=
            np.array(mask.filter(ImageFilter.MinFilter(3))))
    integral = np.pad(np.cumsum(np.cumsum(edge,axis=0),axis=1), ((1,0),(1,0)))
    counts = integral[240:,384:] + integral[:-240,:-384] - integral[:-240,384:] - integral[240:,:-384]
    y,x = np.unravel_index(counts.argmax(),counts.shape)
    return int(x),int(y)


def write(name, outline=False):
    key = name+'-outline' if outline else name
    x,y = boundary(name) if outline else (original[name]['x'],original[name]['y'])
    stats = dict(x=x,y=y,outline=outline)
    files = [reference / (name+'-dust-devils.png')]
    for os,rows in measurements.items():
        field = 'border' if outline else 'edge'
        stats[os] = [float(rows[name][field+'_'+tag]) for tag in ('before','after')]
        files.extend(root/(tag+'-'+os)/(name+'-roughshod.png') for tag in ('before','after'))
    sheet = Image.new('RGB',(384,1200))
    for i,filename in enumerate(files):
        with Image.open(filename) as im:
            assert im.size == (1280,800)
            sheet.paste(im.crop((x,y,x+384,y+240)),(0,240*i))
    if not outline:
        with Image.open(prism / (name+'.webp')) as earlier:
            assert not ImageChops.difference(earlier.convert('RGB').crop((0,0,384,240)),
                                            sheet.crop((0,0,384,240))).getbbox()
    dest = out / (key+'.webp')
    sheet.save(dest,lossless=True,method=3)
    with Image.open(dest) as saved:
        assert not ImageChops.difference(saved.convert('RGB'),sheet).getbbox()
    values[key] = stats


values = {}
for name in original:
    if name in measurements['win']:
        write(name)
assert len(values) == 11
for name in ('mouth-110','shelves-110','bend-110-floor','entrance-150-rooms15-seed879'):
    write(name,True)
(out / 'values.js').write_text('const values = '+json.dumps(values,indent=2)+';\n')
print('PASS',len(values),'sets of five matched crops')
