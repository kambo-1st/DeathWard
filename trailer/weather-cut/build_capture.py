#!/usr/bin/env python3
"""Link a capture-only renderer without warning geometry. Production files stay intact."""
from pathlib import Path
import hashlib,json,subprocess,shlex
root=Path(__file__).resolve().parents[2];build=root/'build';work=Path('/tmp/roughshod-weather-trailer');work.mkdir(exist_ok=True)
vals={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in l}
source=root/'src/render/Renderer.cpp';original=source.read_text();copy=original
call='                enemyWarning(e, run);'
assert copy.count(call)==1
copy=copy.replace(call,'                ++TrailerSuppressedWarnings; // Capture-only: no aiming/landing/stun guides.')
copy=copy.replace('DrawCircle3D(', 'trailerHiddenCircle(').replace('DrawSphereWires(', 'trailerHiddenSphere(')
anchor='namespace dw {\n'
assert copy.count(anchor)==1
copy=copy.replace(anchor,'''unsigned long long TrailerSuppressedWarnings=0,TrailerSuppressedRings=0;
static void trailerHiddenCircle(Vector3,float,Vector3,float,Color){++TrailerSuppressedRings;}
static void trailerHiddenSphere(Vector3,float,int,int,Color){++TrailerSuppressedRings;}
namespace dw {
''',1)
# Keep the exact hub world passes, omitting only UI and helpers in this temporary copy.
copy=copy.replace('townScene_.setDaylight(game.arrivalActive()?(ArrivalQuest::morning(game.campaign.data().world)?2:1):0);','townScene_.setDaylight(2); // Capture: existing morning lighting rig.')
hub_start=copy.index('Action Renderer::hub(const Game &game) {')
hub_ui=copy.index('    if (game.activeHub == HubKind::Redstone) {',hub_start)
copy=copy[:hub_ui]+'    return Action::None; // Capture-only: omit hub HUD.\n'+copy[hub_ui:]
draw_start=copy.index('Action Renderer::draw(const Game &game) {')
switch_at=copy.index('    Action action = Action::None;',draw_start)
copy=copy[:switch_at]+'    if (game.screen == Screen::Hub) return hub(game); // Capture-only: no common overlays.\n'+copy[switch_at:]
renderer=work/'RendererCapture.cpp' ;renderer.write_text(copy)
obj=work/'capture.o';renderer_obj=work/'RendererCapture.o';binary=work/'capture'
base=['/usr/bin/c++',*vals['CXX_DEFINES'],*vals['CXX_INCLUDES'],*vals['CXX_FLAGS'],'-O0']
with (work/'build.log').open('w') as log:
 for cpp,out in [(Path(__file__).with_name('capture.cpp'),obj),(renderer,renderer_obj)]:
  subprocess.run([*base,'-c',str(cpp),'-o',str(out)],stdout=log,stderr=subprocess.STDOUT,check=True)
 args=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text())
 args[args.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj)
 args[args.index('CMakeFiles/deathward.dir/src/render/Renderer.cpp.o')]=str(renderer_obj)
 args[args.index('-o')+1]=str(binary)
 subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
with (work/'hub-build.log').open('w') as log:
 subprocess.run([*base,'-c',str(Path(__file__).with_name('hub_capture.cpp')),'-o',str(work/'hub_capture.o')],stdout=log,stderr=subprocess.STDOUT,check=True)
 args[args.index(str(obj))]=str(work/'hub_capture.o');args[args.index('-o')+1]=str(work/'hub_capture')
 subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
assert source.read_text()==original
(root/'docs/reports/trailer-weather-cut/capture-renderer.json').write_text(json.dumps({'production_renderer_sha256':hashlib.sha256(original.encode()).hexdigest(),'capture_renderer_sha256':hashlib.sha256(copy.encode()).hexdigest(),'changes':['Skip enemyWarning draw call (includes boar windup ring and mounted-gun aim rays)','Suppress circle and wire-sphere primitives in capture Renderer.cpp','Keep real projectiles, trails, sparks, meshes, shadows and physical effects','Omit hub HUD and shared overlays while keeping original scene and actor passes','Use the existing story morning lighting rig for fort views'],'production_source_modified':False},indent=2)+'\n')
print(binary)
