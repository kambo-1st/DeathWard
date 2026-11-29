from pathlib import Path
import hashlib, json

root = Path(__file__).resolve().parents[4]
report = Path(__file__).resolve().parent
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
inputs = json.loads((report/'unchanged-inputs.json').read_text())
for name, expected in inputs.items():
    assert sha(root/name) == expected, 'Changed protected input: '+name
old = json.loads((report/'previous-build.json').read_text())
assert sha(Path(old['path'])) == old['sha256'], 'Previous executable backup changed'
assets = json.loads((root/'assets/npcs/surgeon/manifest.json').read_text())
assert assets['selection'] == 'B/A/A' and len(assets['outputs']) == 5
for row in assets['outputs']:
    path = Path(row['runtime_path'])
    assert sha(root/path) == row['runtime_sha256'], 'Runtime model changed: '+str(path)
    assert sha(root/'build'/path) == row['runtime_sha256'], 'Build staging mismatch: '+str(path)
    assert sha(root/row['source']) == row['source_sha256'], 'Original source changed: '+row['name']
    if 'texture' in row:
        assert sha(root/row['texture']) == row['texture_sha256']
assert (report/'build.exit').read_text().strip() == '0', 'Native build failed'
assert 'PASS actual Game/Renderer:' in (report/'game-review.log').read_text(), 'Missing actual game checks'
assert 'PASS prepared main-game surgeon handoff' in (report/'game-review-prepare.log').read_text()
assert 'PASS fresh-process rendered resume' in (report/'game-review-resume.log').read_text()
assert '100% tests passed' in (report/'ctest.log').read_text(), 'Focused service suite failed'
result = dict(selection='B/A/A', status='integrated; human appearance acceptance pending',
    production_build='pass', unchanged_protected_inputs=len(inputs), installed_and_staged_models=5,
    previous_executable='preserved', generated_site='fourth displayed floor; original service allocation',
    actual_game=['placement and generated scenery clearance','120 rendered/undrawn movement steps equal',
    'click-to-walk service menu','20-coin healing and 35-coin capacity purchase','one purchase per offer',
    'revisit and same-build save','fresh-process rendered resume','75% and 150% staged Apply',
    'ordinary death retry returns to opening floor'], focused_suite='expedition_services',
    interactive_fixture=dict(health_half_hearts=3,capacity_half_hearts=6,coins=55,god_mode=False),
    gameplay_changes=False, human_acceptance=False, cross_build_migration='not tested',
    browser='asset packaging included; build/runtime not tested', optimization='deferred')
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS five selected/staged models,',len(inputs),'protected inputs, previous binary, native/service/Game/resume checks')
