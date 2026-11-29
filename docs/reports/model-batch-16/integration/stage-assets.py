"""Install only the user-selected B/A/A candidate bytes; source packs are read-only."""
from pathlib import Path
import hashlib, json, shutil

root = Path(__file__).resolve().parents[4]
report = root/'docs/reports/model-batch-16'
rows = json.loads((report/'candidates/provenance.json').read_text())
rows += json.loads((report/'candidates/characters.json').read_text())
out = root/'assets/npcs/surgeon'
out.mkdir(parents=True, exist_ok=True)
selected = []
names = {'surgeon-businessman':'surgeon', 'counter-table':'table',
         'medical-case-01':'case', 'bottle':'bottle', 'cup':'cup'}
for row in rows:
    if row['name'] not in names:
        continue
    source = Path(row['output'])
    expected = row.get('sha256', row.get('output_sha256'))
    assert hashlib.sha256(source.read_bytes()).hexdigest() == expected
    target = out/(names[row['name']]+'.glb')
    if target.exists():
        assert hashlib.sha256(target.read_bytes()).hexdigest() == expected, 'Refuse different installed asset'
    else:
        shutil.copy2(source, target)
    selected.append(dict(row, runtime_path=str(target.relative_to(root)), runtime_sha256=expected))
(out/'manifest.json').write_text(json.dumps(dict(selection='B/A/A', candidate_meshes_byte_identical=True,
    role='Existing later-floor Field Surgeon; visual adaptation of owned civilian and furniture',
    authored_cue='Cream/teal medical badge drawn by SurgeonModel', outputs=selected), indent=2)+'\n')
print('PASS five selected meshes installed; original packs unchanged')
