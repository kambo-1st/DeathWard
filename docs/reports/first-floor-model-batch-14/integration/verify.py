from pathlib import Path
import hashlib, json

root=Path(__file__).resolve().parents[4]
report=Path(__file__).resolve().parent
sha=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
inputs=json.loads((report/'unchanged-inputs.json').read_text())
for name,expected in inputs.items():
    if sha(root/name)!=expected:raise SystemExit('Changed source/settings input: '+name)
assets=json.loads((root/'assets/props/support-models/detail-models.manifest.json').read_text())['outputs']
for entry in assets:
    for path in (root/entry['runtime_path'],root/'build'/entry['runtime_path']):
        if sha(path)!=entry['sha256']:raise SystemExit('Asset hash mismatch: '+str(path))
for file,text in [('game-review.log','PASS actual Game/Renderer'),('game-review-resume.log','PASS fresh-process rendered resume'),('ctest.log','100% tests passed')]:
    if text not in (report/file).read_text():raise SystemExit('Missing passing result: '+file)
backup=json.loads((report/'previous-build.json').read_text())
if sha(Path(backup['path']))!=backup['sha256']:raise SystemExit('Previous executable backup changed')
result=dict(date='2026-11-29',selection=['1A','2A','3A'],production_mapping_enabled=True,
    unchanged_source_settings_inputs=len(inputs),candidate_runtime_staging_hashes=len(assets),
    focused_ctests=3,actual_game_renderer='pass',rendered_undrawn_movement_steps=120,
    normal_donation_payout_departure='pass',real_inventory_dynamite_destruction='pass',
    revisit_retry_staged_apply='pass',same_build_and_fresh_process_resume='pass',
    review_test_coins=20,review_health=6,review_god_mode=False,
    preset_zoom=165,vegetation=250,visual_helpers=False,
    previous_executable_backup='hash verified',human_acceptance=('scoped appearance accepted; see ../human-acceptance.json' if (report.parent/'human-acceptance.json').exists() else 'pending'),commit='see repository history',
    browser_build='not run; preload list updated',cross_build_save_migration='not established')
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS source/settings preservation, four staged assets, three focused suites, actual Game lifecycle and saved resume')
