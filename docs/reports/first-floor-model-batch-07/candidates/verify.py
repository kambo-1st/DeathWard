"""Check candidate provenance and scope without claiming gameplay acceptance."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

root = Path(__file__).resolve().parents[4]
report = Path(__file__).resolve().parent
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
records = json.loads((report / 'static-provenance.json').read_text())
choices = json.loads((report / 'choices.json').read_text())
assert len(records) == 12 and len({r['name'] for r in records}) == 12
assert choices['selected'] is None or choices['selected'] == [f'{i}A' for i in range(1, 7)]
assert [r['number'] for r in choices['choices']] == list(range(1, 7))
outputs = []
sources = {}
components = []
animals = []
for record in records:
    assert sha(Path(record['output'])) == record['sha256'], record['name']
    source = root / record['source']
    assert sha(source) == record['source_sha256'], record['source']
    assert subprocess.run(['git', 'diff', '--quiet', 'HEAD', '--', record['source']],
                          cwd=root).returncode == 0
    assert subprocess.run(['git', 'ls-files', '--error-unmatch', record['source']],
                          cwd=root, stdout=subprocess.DEVNULL).returncode == 0
    sources[record['source']] = record['source_sha256']
    outputs.append({'name': record['name'], 'sha256': record['sha256']})
    for part in record.get('components', [record]):
        if part['kind'] != 'complete connected source component':
            continue
        assert part['preservation_verified']
        assert len(part['original_polygons']) == part['retained_faces']
        assert len(part['geometry_uv_material_sha256']) == 64
        components.append({'candidate': record['name'], 'component': part['component'],
                           'faces': part['retained_faces'],
                           'checked_during_export': 'positions/UV/material index'})
    if record['kind'] == 'complete static animal rest-pose derivative':
        assert record['original_faces'] == record['exported_faces']
        animals.append({'candidate': record['name'], 'faces': record['exported_faces']})
assert len(sources) == 4 and len(components) == 6 and len(animals) == 2
assert {(a['candidate'], a['faces']) for a in animals} == {
    ('rabbit_figurine', 630), ('crab_charm', 1470)}
for row in choices['choices']:
    for letter in ['A', 'B']:
        assert row[letter]['file'] in {r['name'] for r in records}
audit = json.loads((root / 'docs/reports/first-floor-model-batch-03/visual-audit.json').read_text())
plan = json.loads((root / 'docs/reports/first-floor-model-batch-06/two-batch-plan.json').read_text())
scheduled = {(r['kind'], r['id']) for r in plan['batch07']['items']}
assert scheduled == {(r['kind'], r['id']) for r in choices['choices']}
assert scheduled <= {(r['kind'], r['id']) for r in audit['items']}
assert audit['owned_pack_item_presentations'] + audit['authored_or_fallback_item_presentations'] == 23
log = (report / 'render.log').read_text()
assert 'PASS twelve source-derived static candidates and twenty-four lit views' in log
views = re.findall(r'^([1-6][AB]).*view=([01]) scale=(\S+) height=(\S+) span=(\S+)$', log, re.M)
assert len(views) == 24
assert len({(v[0], v[1]) for v in views}) == 24
assert all(all(float(value) > 0 for value in v[2:]) for v in views)
images = ['relics-candidates.png', 'charms-candidates.png', 'onion-detail.png',
          'book-detail.png', 'screw-detail.png', 'hanger-detail.png',
          'squeezy-detail.png', 'cancer-detail.png']
for name in images:
    assert (report / name).read_bytes().startswith(b'\x89PNG\r\n\x1a\n')
result = dict(status='pass', production_enabled=choices['production_enabled'], selected=choices['selected'],
              accepted_checkpoint='d176e892', source_files_unchanged_from_HEAD=sources,
              candidate_outputs=outputs, preserved_components=components,
              static_animal_face_counts=animals, rendered_views=len(views),
              image_sha256={name: sha(report / name) for name in images},
              second_batch_exactly_matches_six=True,
              limits=['Preview verification only; no main-game acceptance',
                      'Current production status and human review are documented separately in ../integration'])
(report / 'verification.json').write_text(json.dumps(result, indent=2) + '\n')
print('PASS 12 output hashes, 4 unchanged sources, 6 preserved components, '
      '2 static animals, 24 lit views and exact six-item schedule')
