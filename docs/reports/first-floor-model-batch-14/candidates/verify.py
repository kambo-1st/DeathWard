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
for row in records:
    if sha(Path(row['output'])) != row['sha256'] or sha(root/row['source']) != row['source_sha256']:
        raise SystemExit('Source/output hash mismatch: '+row['name'])
    if 'source_faces' in row and row['faces'] != row['source_faces']:
        raise SystemExit('Incomplete source assembly: '+row['name'])
    if row['name'] == 'miner-hat' and row['faces'] != row['selected_component_faces']:
        raise SystemExit('Incomplete hat component')
log = (report/'render.log').read_text()
if log.count('VIEW choice=') != 12 or 'PASS six choices' not in log:
    raise SystemExit('Missing native preview/bounds result')
for name in ('candidates.png', 'side.png'):
    raw = (report/name).read_bytes()
    if raw[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', raw, 16) != (1120, 1510):
        raise SystemExit('Invalid preview capture: '+name)
result = dict(date='2026-11-29', status='candidate-only', unchanged_inputs=len(inputs),
    source_and_output_hashes='pass', complete_source_face_counts='pass',
    runtime_bounds_and_ground='pass in native preview', lit_views=12,
    production_mapping_enabled=False, choices_pending=True,
    hand_attachment_and_gameplay_integration='pending selection',
    human_acceptance=False)
(report/'verification.json').write_text(json.dumps(result, indent=2)+'\n')
print('PASS',len(inputs),'unchanged source/production/settings inputs; four candidate meshes; twelve lit views')
