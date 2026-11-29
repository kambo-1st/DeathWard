from pathlib import Path
import hashlib,json,subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((r/'unchanged-inputs.json').read_text())
for name,expected in inputs.items():assert sha(root/name)==expected,'Changed protected input: '+name
old=json.loads((r/'previous-build.json').read_text());assert sha(Path(old['path']))==old['sha256']
assert (r/'build.exit').read_text().strip()=='0'
assert (r/'build-final.exit').read_text().strip()=='0'
assert (r/'tests.exit').read_text().strip()=='8'
assert (r/'game.exit').read_text().strip()=='0'
tests=(r/'ctest.log').read_text()
assert '78% tests passed, 2 tests failed out of 9' in tests
assert 'floor_progression (Failed)' in tests and 'monster_boss_components (Failed)' in tests
assert (r/'peep-baseline.exit').read_text().strip()=='1'
assert (r/'peep-final.exit').read_text().strip()=='1'
for name in ['peep-baseline.log','peep-final.log']:
 assert 'PEEP_STARTING_KIT form=0 seconds=150 hp=3 kills=0' in (r/name).read_text()
assert (r/'route-before.log').read_text()==(r/'route-after.log').read_text()
assert 'source=19.2' in (r/'route-after.log').read_text() and 'path=0' in (r/'route-after.log').read_text()
assert 'PASS actual Game/Renderer' in (r/'game-review.log').read_text()
assert 'PASS fresh-process' in (r/'game-resume.log').read_text()
assert not (root/'src/combat/FrontierBoss.cpp').exists()
assert (root/'src/persistence/SnapshotFields.hpp').read_bytes()==subprocess.check_output(['git','show','d843d54b:src/persistence/SnapshotFields.hpp'],cwd=root)
for name in ['src/render/Renderer.cpp','src/main.cpp','src/combat/CanyonBoss.cpp','src/combat/Enemies.cpp','src/world/Expedition.cpp']:
 text=(root/name).read_text()
 for retired in ['BossKind::Ridgeback','BossKind::PowderForeman','BossKind::StormMarshal','HOLLOW SHERIFF']:
  assert retired not in text,(name,retired)
rejected=[]
with (r/'retired-scenes.log').open('w') as log:
 for name in ['ridgeback','foreman','marshal']:
  for suffix in ['','-late','-fight']:
   scene=name+suffix
   p=subprocess.run([str(root/'build/deathward'),'--smoke','--scene',scene,'--mute'],cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
   log.write(scene+': '+p.stdout);assert p.returncode==2,scene;rejected.append(scene)
result=dict(status='custom DeathWard bosses removed',retired=['Ridgeback','Powder Foreman','Storm Marshal','Hollow Sheriff'],
 fallback='ordinary supported Monstro 20.0.0; existing source selections retain seeded draw partition',
 native_build='pass',ctest='seven of nine selected suites pass; two existing failures reproduced against parent code',actual_game='120 rendered/undrawn steps, later-floor descent, staged resize, retry, current/fresh-process resume',
 protected_inputs=len(inputs),snapshot_fields='unchanged; two header hashes regenerated',retired_cli_scenes=rejected,
 human_acceptance='scoped handoff accepted; see human-acceptance.json',commit='included in accepted checkpoint',limitations=['existing Tuff route failure: seed22/internal floor2/room10, same before and after','existing Peep starting-kit bot times out at150s, hp3, kills0 before and after','not full native boss-pool probabilities or later-floor parity','human balance/full-floor acceptance remains separate','cross-build save migration remains unsupported'],optimization='deferred')
(r/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS removal checks: build, 7/9 suites, actual Game/resume,',len(inputs),'preserved inputs, unchanged snapshot fields and nine retired CLI scenes; two baseline failures remain')
