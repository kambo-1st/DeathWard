"""Reproduce the two-build route comparison using the existing pixel tests."""
import csv
import json
from pathlib import Path
import runpy
import sys
import tempfile

root, out = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
ink = Path(__file__).resolve().parents[1] / 'inkwell'
checks = runpy.run_path(str(ink/'compare.py'))
# The earlier two-region comparison verifies camera, terrain, route geometry
# and deselected frames across both desktops before creating lossless crops.
with tempfile.TemporaryDirectory(dir=root) as tmp:
    work = Path(tmp)
    checks['compare'](root, work, umber=True)
    table = (work/'routes.tsv').read_text()
    (out/'routes.tsv').write_text(table.replace('Mesquite ', 'Relief ').replace('Umber ', 'Sepia '))
    data = json.loads((work/'metrics.js').read_text().split('=',1)[1].strip().rstrip(';'))
    show = {k:v for k,v in data.items() if k.endswith(('-640x480','-1280x800','-1920x1080'))}
    assert len(show)==18
    for key in show:
        name = key+'.webp'
        (out/name).write_bytes((work/name).read_bytes())
    (out/'metrics.js').write_text("const measurements=" + json.dumps(show, indent=1) + ";\n")

with (out/'shadows.tsv').open('w',newline='') as stream:
    writer = csv.writer(stream,delimiter='\t',lineterminator='\n')
    writer.writerow(['View','Lighter pixels','Darker pixels','Relief light error','Sepia light error',
                     'Relief shadow error','Sepia shadow error'])
    for os in ('linux','win'):
        for group in ('rim','rim-extra'):
            a,b = [checks['table'](root/phase/os/(group+'-parts.tsv')) for phase in ('before','after')]
            assert len(a)==15 and a.keys()==b.keys()
            for name in a:
                raw = json.loads((root/'before'/os/group/(name+'.json')).read_text())
                assert a[name][:2]==b[name][:2]
                writer.writerow([os+'-'+name+'x'+str(raw['height']),*a[name][:2],
                                 a[name][2],b[name][2],a[name][3],b[name][3]])
