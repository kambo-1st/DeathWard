"""Read-only proof of batch10 assets and explicitly retained inputs."""
from pathlib import Path
import hashlib,json,subprocess
root=Path.cwd();report=root/'docs/reports/first-floor-model-batch-10';out=report/'integration'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
before=json.loads((report/'candidates/unchanged-inputs.json').read_text())
retained=['src/render/PickupModels.hpp','src/render/BreakableModels.hpp','src/world/DungGeometry.hpp','src/combat/Simulation.hpp','assets/town/town.glb','assets/frontier/town.glb','docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json']
checks={p:dict(before=before[p],after=sha(root/p)) for p in retained}
assert all(v['before']==v['after'] for v in checks.values())
old=Path('/home/kambo/.local/share/deathward/reviews/first-floor-model-batch-10/previous-build/deathward-before-batch10')
assert sha(old)==before['build/deathward']
def function(text,name):
 start=text.index('void '+name+'(');end=text.index('{',start);depth=1;i=end+1
 while depth:
  if text[i]=='{':depth+=1
  if text[i]=='}':depth-=1
  i+=1
 return text[start:i]
oldrender=subprocess.check_output(['git','show','4046e367:src/render/Renderer.cpp'],text=True)
a=function(oldrender,'breakableModel');b=function((root/'src/render/Renderer.cpp').read_text(),'breakableModel')
assert a==b,'retained dung intact/damaged/remnant render changed'
models=json.loads((root/'assets/props/medicine-models/manifest.json').read_text())['models']
assert len(models)==14
assets=[]
for m in models:
 p=root/m['output'];staged=root/'build'/m['output']
 assert sha(p)==sha(staged)==m['sha256']
 assert sha(root/m['source'])==m['source_sha256']
 assert sha((root/m['source']).with_name('town.manifest.json'))==m['manifest_sha256']
 assets.append(dict(path=m['output'],sha256=m['sha256'],staged_matches=True))
for log in ['game-review.log','game-review-resume.log','game-review-prepare.log']:
 text=(out/log).read_text();assert 'PASS ' in text and 'FAIL ' not in text
assert '100% tests passed' in (out/'ctest.log').read_text()
result=dict(selection=['1A','2A','keep existing poop/remnants'],native_build='pass',focused_suites=['coin_purse_pill_delivery','temperance_delivery'],actual_game_renderer='pass; see game-review.log',fresh_process_resume='pass',paused_handoff='pass',assets=assets,retained_inputs=checks,retained_breakable_function_sha256=hashlib.sha256(a.encode()).hexdigest(),previous_executable=dict(path=str(old),sha256=sha(old)),current_executable_sha256=sha(root/'build/deathward'),human_acceptance=('scoped appearance accepted; see ../human-acceptance.json' if (report/'human-acceptance.json').exists() else 'pending'),browser='not run',optimization='deferred',full_native_parity='unfinished',cross_build_saves='not tested; use preserved executable for old live saves')
(out/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS 14 staged assets; source packs/preset/Simulation/poop unchanged; old executable preserved; scoped checks complete')
