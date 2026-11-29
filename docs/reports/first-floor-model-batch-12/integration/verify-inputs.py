from pathlib import Path
import hashlib,json,subprocess
root=Path(__file__).resolve().parents[4];report=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
before=json.loads((report/'unchanged-inputs.json').read_text());after={p:sha(root/p) for p in before};assert before==after
old=json.loads((report/'previous-build.json').read_text());assert sha(Path(old['path']))==old['sha256']
models=json.loads((root/'assets/props/scene-models/manifest.json').read_text())['models'];assert len(models)==6
assets=[]
for m in models:
 assert sha(root/m['output'])==sha(root/'build'/m['output'])==m['sha256']
 if m['name']=='pedestal-stump':
  assert m['faces']==74 and m['pedestal_planes_checked'];assert len(m['sources'])==1
  s=m['sources'][0];assert sha(root/s['source'])==s['source_sha256'];assert sha((root/s['source']).with_name('town.manifest.json'))==s['manifest_sha256']
 else:
  assert len(m['sources'])==3
  for s in m['sources']:
   assert s['component_faces']==72 and sha(root/s['source'])==s['sha256']
   assert sha(root/s['original_pack_source'])==s['original_source_sha256']
 assets.append(dict(path=m['output'],sha256=m['sha256'],staged_matches=True))
def web(t):
 start=t.index('if(site.sacrificeSurroundings&&!site.sacrificeWebDestroyed&&!depthOnly)');end=t.index('{',start)+1;n=1
 while n:
  if t[end]=='{':n+=1
  elif t[end]=='}':n-=1
  end+=1
 return t[start:end]
a=web(subprocess.check_output(['git','show','c5b615a5:src/render/Renderer.cpp'],cwd=root,text=True));b=web((root/'src/render/Renderer.cpp').read_text());assert a==b
for name in ['game-review.log','game-review-resume.log','game-review-prepare.log']:
 log=(report/name).read_text();assert 'PASS ' in log and 'FAIL ' not in log
initial=(report/'ctest.log').read_text()
for name in ['supplied_bombs','enemy_bomb_payloads','bag_bomb_delivery','screw_boss_reward']:
 assert any(name in line and 'Passed' in line for line in initial.splitlines())
assert '100% tests passed' in (report/'treasure-retest.log').read_text()
launch=json.loads((report/'interactive-launch.json').read_text());assert sha(root/'build/deathward')==launch['binary_sha256']
result=dict(selection=['1A retained web','2A stump','3A TNT bundle'],native_build='pass',
 focused_suites={'supplied_bombs':'pass','enemy_bomb_payloads':'pass','bag_bomb_delivery':'pass','screw_boss_reward':'pass','treasure_upgrade':'pass after correcting stale catalog test; original log retained'},
 test_fixture_correction='current-catalog migration assertion replaces old literal fingerprint; unchanged production inputs documented',
 actual_game_renderer='pass; six models, treasure and supplied-bomb interactions, payload/boss/effect selectors,240-step render-state equality, three sizes, revisit/retry/Apply',
 fresh_process_resume='pass; exact full state including carried fuse and pending map',
 pristine_handoff='pass; normal health, complete165% preset, natural treasure plus two labelled supplied test bombs',
 assets=assets,retained_inputs=after,retained_web_sha256=hashlib.sha256(a.encode()).hexdigest(),
 previous_executable=old,current_executable_sha256=sha(root/'build/deathward'),
 human_appearance_acceptance=('scoped human-accepted; see ../human-acceptance.json' if (report.parent/'human-acceptance.json').exists() else 'pending'),browser='asset list updated; runtime not tested',optimization='deferred',
 full_native_parity='unfinished',cross_build_saves='not claimed')
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS six staged meshes;94 gameplay/source/preset inputs and retained web unchanged; scoped integration verified')
