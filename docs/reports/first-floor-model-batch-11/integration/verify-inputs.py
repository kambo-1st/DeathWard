from pathlib import Path
import hashlib,json,subprocess
root=Path.cwd();report=root/'docs/reports/first-floor-model-batch-11/integration'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
before=json.loads((report/'unchanged-inputs.json').read_text());after={p:sha(root/p) for p in before};assert before==after,'gameplay/source/preset changed'
old=json.loads((report/'previous-build.json').read_text());assert sha(Path(old['path']))==old['sha256']
models=json.loads((root/'assets/props/hazard-models/manifest.json').read_text())['models'];assert len(models)==7
assets=[]
for m in models:
 assert sha(root/m['output'])==sha(root/'build'/m['output'])==m['sha256']
 for src in m['sources']:
  assert sha(root/src['source'])==src['source_sha256']
  assert sha((root/src['source']).with_name('town.manifest.json'))==src['manifest_sha256']
 assets.append(dict(path=m['output'],sha256=m['sha256'],staged_matches=True))
assert next(m for m in models if m['name']=='rock-angular')['sources'][0]['faces']==210
assert next(m for m in models if m['name']=='rock-angular-broken')['sources'][0]['faces']==74
# Poop and its damage/remnant presentation remain byte-identical.
def dung(text):
 start=text.index('    if(p.kind==BreakableKind::Dung) {');i=text.index('{',start)+1;depth=1
 while depth:
  if text[i]=='{':depth+=1
  if text[i]=='}':depth-=1
  i+=1
 return text[start:i]
a=dung(subprocess.check_output(['git','show','51fe66a1:src/render/Renderer.cpp'],text=True));b=dung((root/'src/render/Renderer.cpp').read_text());assert a==b
for file in ['game-review.log','game-review-resume.log','game-review-prepare.log']:
 t=(report/file).read_text();assert 'PASS ' in t and 'FAIL ' not in t
assert '100% tests passed' in (report/'ctest.log').read_text()
result=dict(selection=['1A','2A','3A'],native_build='pass',focused_suites=['heart_rock_room','combat_rock_room','yellow_plate_delivery','sacrifice_destructibles_delivery','sacrifice_spikes_delivery'],actual_game_renderer='pass; seven loaded meshes, fitted bounds,120-step render-state equality, real bomb/walking interactions, three sizes, retry/Apply',fresh_process_resume='pass; exact full state',pristine_handoff='pass; normal health, unchanged preset, no injected actors',human_appearance_acceptance=('scoped human-accepted; see ../human-acceptance.json' if (report.parent/'human-acceptance.json').exists() else 'pending'),assets=assets,retained_inputs=after,retained_dung_block_sha256=hashlib.sha256(a.encode()).hexdigest(),previous_executable=old,current_executable_sha256=sha(root/'build/deathward'),test_fixture_correction='initial route crossed central spikes on the way to the plate; now walks around before testing independent payments; no gameplay change',browser='not run',optimization='deferred',full_native_parity='unfinished',cross_build_saves='not claimed; prior executable preserved')
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n');print('PASS seven staged assets; gameplay/source/preset/poop unchanged; prior binary preserved; scoped validation complete')
