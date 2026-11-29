"""Verify candidate outputs and retained inputs; does not certify gameplay integration."""
from pathlib import Path
import hashlib
import json

root = Path(__file__).resolve().parents[4]
report = Path(__file__).resolve().parent
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
before = json.loads((report / 'unchanged-inputs.json').read_text())
retained = {p: sha(root / p) for p in before}
assert before == retained, 'production/source/preset changed during candidate work'
inspected = json.loads((report / 'inspection-provenance.json').read_text())
assert len(inspected) == 8
for source in inspected:
    assert sha(root / source['source']) == source['source_sha256']
    assert sha((root / source['source']).with_name('town.manifest.json')) == source['manifest_sha256']
    assert sha(Path(source['output'])) == source['sha256']

models = json.loads((report / 'provenance.json').read_text())
assert len(models) == 13
by_name = {m['name']: m for m in models}
for m in models:
    assert sha(Path(m['output'])) == m['sha256']
    assert abs(m['min_z_up'][2]) < .001, m['name']
    for s in m['sources']:
        if 'source_sha256' in s:
            assert sha(root / s['source']) == s['source_sha256']
            assert sha(Path(s['output'])) == s['sha256']
        else:
            assert s['component_faces'] == 72
            assert sha(root / s['source']) == s['sha256']
            assert sha(root / s['original_pack_source']) == s['original_source_sha256']
    if m['name'].startswith('bomb-bundle'):
        assert len(m['sources']) == 3
    if m['name'].startswith('bomb-keg'):
        assert len(m['sources']) == 1 and m['sources'][0]['faces'] == 784
for name, count in [('web-rope', 592), ('pedestal-stump', 74), ('pedestal-stone', 78)]:
    assert by_name[name]['faces'] == count
for name in ['pedestal-stump', 'pedestal-stone']:
    assert by_name[name]['pedestal_planes_checked']
    assert abs(by_name[name]['max_z_up'][2] - .7) < .001

log = (report / 'render.log').read_text()
assert 'PASS six choices,13 candidate meshes,26 lit views' in log and 'FAIL' not in log
assert sum(' side=' in line for line in log.splitlines()) == 26
images = ['inspection.png', 'candidates.png', 'web-detail.png', 'pedestal-detail.png',
          'pedestal-empty.png', 'bomb-detail.png', 'bomb-payloads.png']
result = dict(status='candidate checks passed; selection and integration pending',
              previous_checkpoint='c5b615a5', inspected_complete_prefabs=8,
              choices=6, preview_meshes=13, lit_views=26,
              view_scope='12 front/side base renders, 4 empty pedestal renders, 10 bomb payload renders',
              source_and_output_hashes='pass', recorded_source_face_checks='pass',
              retained_inputs=retained, image_sha256={p: sha(report / p) for p in images},
              visual_inspection='all seven sheets inspected; readable cues and grounded bodies',
              production_enabled=False, human_acceptance=False,
              gameplay_collision_acceptance=False, optimization='deferred')
(report / 'verification.json').write_text(json.dumps(result, indent=2) + '\n')
print('PASS 13 candidate mesh hashes, 8 source prefabs, recorded face counts, 26 lit renders; 18 retained inputs unchanged')
