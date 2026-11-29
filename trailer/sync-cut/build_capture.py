#!/usr/bin/env python3
"""Link a capture-only renderer without warning geometry. Production files stay intact."""
from pathlib import Path
import hashlib,json,subprocess,shlex
root=Path(__file__).resolve().parents[2];build=root/'build';work=Path('/tmp/roughshod-sync-trailer');work.mkdir(exist_ok=True)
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
renderer=work/'RendererCapture.cpp';renderer.write_text(copy)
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
assert source.read_text()==original
(root/'docs/reports/trailer-sync-cut/capture-renderer.json').write_text(json.dumps({'production_renderer_sha256':hashlib.sha256(original.encode()).hexdigest(),'capture_renderer_sha256':hashlib.sha256(copy.encode()).hexdigest(),'changes':['Skip enemyWarning draw call (includes boar windup ring and mounted-gun aim rays)','Suppress circle and wire-sphere primitives in capture Renderer.cpp','Keep real projectiles, trails, sparks, meshes, shadows and physical effects'],'production_source_modified':False},indent=2)+'\n')
print(binary)
