"""Project the four-room test and the public floor surveys from the same stair camera."""
import json
from pathlib import Path
import sys
import subprocess

root = Path(sys.argv[1]).resolve()
v = next(v for v in json.loads((root/'linux/camera.json').read_text()) if v['name']=='stairs')
scene = root / 'fitted'
scene.mkdir(exist_ok=True)
views = []
for r in json.loads((root/'audit/views.json').read_text()):
    if r['seed'] != 42 or not (r['name'].startswith('floor-') or r['name']=='west-110'):
        continue
    r['target']=[v['x'],v['floor']+.85,v['z']]
    r['eye']=[a+b for a,b in zip(r['target'],v['eye'])]
    views.append(r)
assert len(views)>=4
(scene/'views.json').write_text(json.dumps(views,indent=2)+'\n')
subprocess.run(['node','scripts/canyon-cliff-reference.mjs',scene,'../test-isaac'],check=True)
