from pathlib import Path
import hashlib,json,re
root=Path(__file__).resolve().parents[4]
report=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((report/'unchanged-inputs.json').read_text())
for path,expected in inputs.items():
    if sha(root/path)!=expected:raise SystemExit('Changed protected input: '+path)
assets=json.loads((root/'assets/props/scene-models/story-props.manifest.json').read_text())['outputs']
for row in assets:
    for base in (root,root/'build'):
        if sha(base/row['runtime_path'])!=row['sha256']:raise SystemExit('Staged asset mismatch: '+row['name'])
for name,marker in [('build-final.log','Built target deathward'),('game-review.log','PASS actual Game/Renderer'),('game-review-boards.log','PASS three hub views and real Next Scene button'),('game-review-resume-final.log','PASS fresh-process rendered resume'),('game-review-prepare-final.log','PASS paused interactive survey handoff')]:
    if marker not in (report/name).read_text():raise SystemExit('Missing result: '+name)
tests=(report/'ctest.log').read_text()
if 'arrival_quest' not in tests or 'imported_town_navigation' not in tests or tests.count('Passed')!=2:raise SystemExit('Expected two passing focused suites')
if 'Invalid save collection size' not in tests:raise SystemExit('Reinspect changed expedition regression')
diagnostic=(report/'expedition-scope.log').read_text()
if 'PHASE saveCompatibility\nFAIL Invalid save collection size' not in diagnostic:raise SystemExit('Missing compatibility failure localization')
backup=json.loads((report/'previous-build.json').read_text())
if sha(Path(backup['path']))!=backup['sha256']:raise SystemExit('Changed old executable backup')
fingerprint=re.search(r'ExpeditionBuild\[\]="([a-f0-9]+)"',(root/'build/ExpeditionBuild.hpp').read_text()).group(1)
handoff=Path((report/'interactive-save-path.txt').read_text().strip())
if fingerprint.encode() not in handoff.read_bytes():raise SystemExit('Prepared save does not match the final build')
acceptance=json.loads((report.parent/'human-acceptance.json').read_text())
if acceptance['status']!='scoped human appearance accepted':raise SystemExit('Missing scoped acceptance')
result=dict(date='2026-11-29',selection=['1A','2A','3A'],production_mapping_enabled=True,
    source_settings_inputs_unchanged=len(inputs),candidate_runtime_staging_hashes=len(assets),
    board_mount='existing owned fence post,14th protected input; no replacement of source frame',
    actual_game_scenes=8,rendered_undrawn_steps=120,record_clicks_and_revisit='pass',
    hub_mission_interaction='Black Creek/Frontier pass; Fort Mercy quest gating retained',
    final_board_views_and_button='pass',retry_and_staged_apply='pass',
    same_build_record_resume='pass',final_build_fresh_process_resume='pass',
    focused_suites_passed=['arrival_quest','imported_town_navigation'],
    open_failure={'suite':'expedition','section':'saveCompatibility','message':'Invalid save collection size','test_and_persistence_code':'unchanged','preceding_sections_completed':['plans','layouts','journey','witnesses']},
    original_preset_zoom=165,vegetation=250,visual_helpers=False,review_health_half_hearts=6,
    review_context='cleared generated encounters; no extra currency/items granted; normal debug-clear drops may remain',
    browser='preload entries only; build not run',cross_build_migration='not established',optimization='deferred',
    previous_executable='preserved and hash checked',build_fingerprint=fingerprint,binary_sha256=sha(root/'build/deathward'),human_acceptance=acceptance['status'],acceptance_record='../human-acceptance.json',commit=acceptance['checkpoint'])
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS14 protected inputs,4 staged meshes,8 game scenes,final hub button and fresh-process resume;2 suites pass,1 legacy fixture remains open')
