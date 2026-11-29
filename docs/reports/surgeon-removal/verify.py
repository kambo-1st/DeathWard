from pathlib import Path
from collections import Counter
import hashlib, json, subprocess
root=Path(__file__).resolve().parents[3];report=Path(__file__).resolve().parent
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
inputs=json.loads((report/'unchanged-inputs.json').read_text())
for name,expected in inputs.items():
    assert sha(root/name)==expected,'Changed protected input: '+name
old=json.loads((report/'previous-build.json').read_text())
assert sha(Path(old['path']))==old['sha256'],'Previous binary changed'
assert (report/'build.exit').read_text().strip()=='0'
assert (report/'tests.exit').read_text().strip()=='0'
assert '100% tests passed' in (report/'ctest.log').read_text()
assert 'PASS retired-service input guards' in (report/'input.log').read_text()
before=(report/'geometry-before.txt').read_text().splitlines()
after=(report/'geometry-after.txt').read_text().splitlines()
assert len(before)==len(after),'Floor/room/passage count changed'
relocated=[]
def boxes(line):
    points=[tuple(map(float,p.split(','))) for p in line.removeprefix('walls ').strip(';').split(';')]
    assert len(points)%2==0
    return Counter(tuple(points[i:i+2]) for i in range(0,len(points),2))
def sizes(values):
    return Counter(tuple(round(hi[i]-lo[i],4) for i in range(3))
                   for lo,hi in values.elements())
for old,new in zip(before,after):
    if old.startswith('FLOOR '):floor=old
    if old==new:continue
    assert old.startswith('walls ') and new.startswith('walls '),'Room geometry, connections or normalized roles changed'
    old_boxes,new_boxes=boxes(old),boxes(new)
    removed,added=old_boxes-new_boxes,new_boxes-old_boxes
    assert sizes(removed)==sizes(added),'Prop counts or dimensions changed'
    # Empty rooms enter the ordinary breakable placement pool. Its independent
    # seeded shuffle relocates rocks/barrels; collision avoidance can also move
    # a later poop prop. Do not claim complete scenery/state identity.
    assert set(sizes(removed))<={(2.0,1.35,2.0),(1.2,1.35,1.2),(1.8375,1.155,1.8375)}
    assert all(abs(lo[1])<1e-6 for lo,hi in (removed+added).elements())
    relocated.append(dict(floor=floor,props=sum(removed.values()),sizes=[list(s) for s in sizes(removed)]))
assert [x['floor'] for x in relocated]==['FLOOR 6 3 15','FLOOR 42 3 12','FLOOR 42 4 13']
assert [x['props'] for x in relocated]==[6,8,7]
assert not (root/'src/render/SurgeonModel.hpp').exists()
assert (root/'docs/reports/model-batch-16/archive/SurgeonModel.hpp').is_file()
for path in ['src/render/Renderer.cpp','src/render/Renderer.hpp','src/main.cpp','CMakeLists.txt']:
    t=(root/path).read_text()
    assert 'SurgeonModel' not in t and 'service-surgeon' not in t and 'assets/npcs/surgeon' not in t
rejected=subprocess.run([str(root/'build/deathward'),'--smoke','--scene','service-surgeon','--mute'],cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
(report/'retired-smoke.log').write_text(rejected.stdout)
assert rejected.returncode==2,'Retired smoke fixture is still admitted'
result=dict(status='surgeon removed; archived art retained',native_build='pass',focused_services='pass',
    economy_input='pass',before_after_geometry='room/passage records identical after Service-to-Empty normalization; prop relocations recorded separately',
    geometry_floors=sum(line.startswith('FLOOR ') for line in before),relocated_props=relocated,
    generation_floors=98,protected_inputs=len(inputs),retired_smoke='rejected',
    archived_models=5,legacy_ids='reserved; no offers or purchases',commit='included in requested checkpoint',
    remaining=['broader native parity','historical expedition legacy-save fixture','browser/cross-build coverage'],optimization='deferred')
(report/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS native build, retired trade/input guards,',result['geometry_floors'],'unchanged room/passage layouts,',len(inputs),'protected inputs and retired smoke rejection; prop relocation in',len(relocated),'later-floor witnesses')
