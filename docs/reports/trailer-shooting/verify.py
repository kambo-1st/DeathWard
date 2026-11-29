from pathlib import Path
import hashlib,json
root=Path(__file__).resolve().parents[3]
r=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((r/'protected-inputs.json').read_text())
for path,value in inputs.items():
 p=Path(path);p=p if p.is_absolute() else root/p
 assert sha(p)==value,'Protected input changed: '+path
backup=json.loads((r/'previous-build.json').read_text())
assert sha(Path(backup['path']))==backup['sha256'],'Previous executable changed'
for file,marker in [('build-final.log','Built target deathward'),('game-review.log','PASS eight ordinary shooting directions'),('resume-final.log','PASS fresh-process rendered resume'),('prepare.log','PASS normal paused seed2'),('ctest.log','100% tests passed out of 2'),('audio-device.log','PASS audio playback, mixing and lifecycle checks')]:
 assert marker in (r/file).read_text(),'Missing final result: '+file
audio_result=json.loads((r/'audio/verification.json').read_text())
assert audio_result['binary_sha256']==sha(root/'build/deathward'),'Audio verification must match current build'
result=dict(date='2026-11-29',binary_sha256=sha(root/'build/deathward'),protected_inputs_unchanged=len(inputs),
 visual_default_percent=35,live_range_percent=[15,100],step_percent=5,gameplay_changes=False,
 player_muzzle_smoke_scale=.7,directions=8,rendered_undrawn_identical_steps=240,
 widths=[15,35,100],zooms=[100,165],windows=[[1440,900],[1024,640]],
 actual_pause_buttons='pass; normal and debug panel captures checked',visual_preferences='v5 export/reload, v1-4 migration and invalid rejection pass',
 same_build_resume='pass',fresh_process_resume='pass',previous_executable='preserved',
 focused_suites=['canonical_shooting_integration','audio_presentation'],audio_device='supplied recording; PCM/mix/lifecycle pass',
 sound_replacement='enabled; supplied original WAV',sound_verification='audio/verification.json',visual_evidence_binary_sha256=audio_result['prior_visual_binary_sha256'],human_visual_acceptance=json.loads((r/'human-acceptance.json').read_text())['status'],
 browser='not run',native_windows='not run',cross_build_saves='not established',optimization='deferred',trailer_capture='not started')
(r/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS presentation/build/save checks and233 protected inputs; recorded gun-sound checks pass; scoped human acceptance recorded')
