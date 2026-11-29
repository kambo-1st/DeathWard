from pathlib import Path
import json,hashlib
root=Path(__file__).resolve().parents[4];report=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
before=json.loads((report/'unchanged-inputs.json').read_text());retained={p:sha(root/p) for p in before};assert before==retained,'production/source/preset changed during candidate work'
models=json.loads((report/'provenance.json').read_text());assert len(models)==12
for m in models:
 assert sha(Path(m['output']))==m['sha256']
 for s in m['sources']:
  src=s['source'];assert sha(root/src['source'])==src['source_sha256']
  assert sha((root/src['source']).with_name('town.manifest.json'))==src['manifest_sha256']
for name,count in [('rock-angular',210),('rock-cluster',250),('rock-angular-spent',74),('rock-cluster-spent',68)]:
 assert next(m for m in models if m['name']==name)['faces']==count
for m in models:
 for s in m['sources']:
  if s['name']=='quarry-planks-03':assert s['component']==2 and s['faces']==52
  if s['name']=='iron-panel':assert s['faces']==268
  if s['name']=='pike-fence-01':assert s['component']==0 and s['faces']==48 # input to documented tip cut
text=(report/'render.log').read_text();assert 'PASS six choices/twelve meshes;24 lit state/views' in text and 'FAIL' not in text
assert sum(' spent=' in line for line in text.splitlines())==24
result=dict(status='candidate geometry checks passed; choices and integration pending',previous_checkpoint='51fe66a1',inspected_complete_prefabs=12,choices=6,preview_meshes=12,lit_state_angle_views=24,source_body_and_component_face_checks='pass; adapted tip cuts recorded separately',source_and_output_hashes='pass',retained_inputs=retained,visual_inspection='candidate sheet and all three state/detail sheets inspected',production_enabled=False,human_acceptance=False,gameplay_collision_acceptance=False,optimization='deferred')
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS 12 preview mesh hashes, source/body/component checks,24 lit views; production/source/preset unchanged')
