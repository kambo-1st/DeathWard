"""Stage the selected candidate bytes; rerun candidates/export.py first if needed."""
from pathlib import Path
import hashlib, json, shutil

root = Path(__file__).resolve().parents[4]
rows = json.loads((root/'docs/reports/first-floor-model-batch-14/candidates/provenance.json').read_text())
target_dir = root/'assets/props/support-models'
for row in rows:
    source = Path(row['output'])
    if hashlib.sha256(source.read_bytes()).hexdigest() != row['sha256']:
        raise SystemExit('Candidate has changed: '+str(source))
    name = 'beggar-'+row['name'] if row['name'] in ('cup', 'cue-token') else row['name']
    target = target_dir/(name+'.glb')
    shutil.copy2(source, target)
    row['runtime_path'] = str(target.relative_to(root))
(target_dir/'detail-models.manifest.json').write_text(json.dumps({
    'selection': 'A/A/A', 'candidate_meshes_byte_identical': True, 'outputs': rows}, indent=2)+'\n')
print('PASS four selected candidate meshes staged; original source packs unchanged')
