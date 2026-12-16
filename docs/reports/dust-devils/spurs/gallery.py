"""Pack native crops from four matched views for the offline viewer."""
import csv
import json
from pathlib import Path
import sys
from PIL import Image, ImageChops

out = Path(__file__).resolve().parent
root = Path(sys.argv[1])
views = [
    ('pursuit', 'stride', 'Mid-stride'), ('pursuit', 'lower', 'Stair foot'),
    ('pursuit', 'descent', 'Walking down'), ('pursuit', 'ascent', 'Second outlaw climbing'),
    ('pursuit', 'return', 'Second outlaw returning'), ('span','top-mark','Top of the chute'),
    ('span','low-mark','Chute exit'), ('span','east-end','East landing'),
    ('span','east-span','East span'), ('visibility','coat-lamp','Beside the lantern'),
    ('underpass','pass-5','Walking past the lantern'), ('visibility','coat-camp','South road'),
]
rows = {}
for os in ('win', 'linux'):
    with (out/(os+'-survey.tsv')).open() as stream:
        for record in csv.DictReader(stream,delimiter='\t'):
            rows[os,record['name']] = record

def reference(folder, name):
    v = next(r for r in json.loads((folder/'donor.json').read_text()) if r['name']==name)
    return v['feet'], folder/(name+('-source-under.png' if v['alpha']<1 else '-source.png'))

values = {}
for group, name, title in views:
    raw = root/'base-linux'/group
    fit = root/'new-floor-linux'/group/'survey'
    (x,y), original = reference(raw, name)
    feet, adapted = reference(fit, name)
    assert feet == [x,y]
    x, y = round(x), round(y)
    bounds = (x-192, y-168, x+192, y+72)
    paths = [original, adapted]
    entry = dict(title=title, group=group, changed=bool(int(rows['win',name]['changed'])))
    for os in ('win','linux'):
        paths.extend(root/(build+os)/group/(name+'-roughshod.png') for build in ('floor-', 'new-floor-'))
        row = rows[os,name]
        entry[os] = [float(row[t+'_gap']) for t in ('source','before','after')]
    sheet = Image.new('RGB',(384,240*len(paths)))
    for i, path in enumerate(paths):
        with Image.open(path) as frame:
            assert frame.size == (1280,800)
            sheet.paste(frame.crop(bounds),(0,240*i))
    dest=out/(name+'.webp')
    sheet.save(dest,lossless=True)
    with Image.open(dest) as saved:
        assert ImageChops.difference(sheet,saved.convert('RGB')).getbbox() is None
    values[name] = entry
(out/'values.js').write_text('const scenes = '+json.dumps(values,indent=2)+';\n')
print('PASS',len(views),'lossless six-frame strips')
