from pathlib import Path
import hashlib, json, struct

root = Path(__file__).resolve().parents[4]
report = Path(__file__).resolve().parent
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
inputs = json.loads((report/'unchanged-inputs.json').read_text())
for name, expected in inputs.items():
    if sha(root/name) != expected:
        raise SystemExit('Changed protected input: '+name)
records = json.loads((report/'provenance.json').read_text())
def glb_triangles(path):
    raw = path.read_bytes()
    assert raw[:4] == b'glTF' and struct.unpack_from('<I', raw, 4)[0] == 2
    count, kind = struct.unpack_from('<II', raw, 12)
    assert kind == 0x4E4F534A
    doc = json.loads(raw[20:20+count])
    return sum(doc['accessors'][p['indices']]['count']//3 for m in doc['meshes'] for p in m['primitives'])

for row in records:
    if sha(Path(row['output'])) != row['sha256'] or sha(root/row['source']) != row['source_sha256']:
        raise SystemExit('Source/output hash mismatch: '+row['name'])
    if 'source_faces' in row and row['faces'] != row['source_faces']:
        raise SystemExit('Incomplete source assembly: '+row['name'])
    if glb_triangles(Path(row['output'])) != row['source_faces']:
        raise SystemExit('Static runtime face mismatch: '+row['name'])
log = (report/'render.log').read_text()
if log.count('VIEW choice=') != 12 or 'PASS six choices' not in log:
    raise SystemExit('Missing native preview/bounds result')
characters = json.loads((report/'characters.json').read_text())
for row in characters:
    for field in ('source', 'texture', 'prefab', 'animation_source'):
        expected = row['animation_sha256' if field == 'animation_source' else field+'_sha256']
        if sha(root/row[field]) != expected:
            raise SystemExit('Character source changed: '+row['name']+' '+field)
    if sha(Path(row['output'])) != row['output_sha256']:
        raise SystemExit('Character output changed: '+row['name'])
    triangles = glb_triangles(Path(row['output']))
    if triangles != row['source_triangles'] or f"HUMAN {row['name']} triangles={triangles} height=2.2" not in log:
        raise SystemExit('Character face mismatch: '+row['name'])
    if row['neck_cut_z'] is not None or log.count('POSE '+row['name']+' ') != 10:
        raise SystemExit('Incomplete character or missing pose checks: '+row['name'])
for name in ('candidates.png', 'side.png'):
    raw = (report/name).read_bytes()
    if raw[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', raw, 16) != (1120, 1510):
        raise SystemExit('Invalid preview capture: '+name)
result = dict(date='2026-11-29', status='candidate-only', unchanged_inputs=len(inputs),
    source_and_output_hashes='pass', complete_source_face_counts='pass',
    runtime_bounds_and_ground='pass in native preview', lit_views=12,
    complete_static_meshes=len(records), civilian_characters=len(characters),
    animated_clamped_samples=20,
    production_mapping_enabled=False, choices_pending=True,
    scene_placement_and_gameplay_integration='pending selection',
    human_acceptance=False)
(report/'verification.json').write_text(json.dumps(result, indent=2)+'\n')
print('PASS',len(inputs),'unchanged source/production/settings inputs; six complete props; two complete characters; twenty animation samples; twelve lit views')
