"""Rebuild the three changed objects from the task's parent; leave the main build intact."""
from pathlib import Path
import concurrent.futures, hashlib, shutil, subprocess, json
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
w=Path('/tmp/deathward-boss-regression-fixes/parent');w.mkdir(parents=True,exist_ok=True)
parent='fc6a3930';names=['SegmentedBoss','LokiBoss','HornfelBoss']
# Only these three production objects differ from the parent in this task.
changed=subprocess.check_output(['git','diff','--name-only',parent,'--','src'],cwd=root,text=True).splitlines()
assert set(changed)=={f'src/combat/{n}.cpp' for n in names},changed
lib=w/'libdeathward_parent.a';shutil.copy2(root/'build/libdeathward_core.a',lib)
def compile_old(name):
 source=w/(name+'.cpp');source.write_bytes(subprocess.check_output(['git','show',f'{parent}:src/combat/{name}.cpp'],cwd=root))
 obj=w/(name+'.cpp.o')
 with (w/(name+'.log')).open('w') as log:subprocess.run(['c++','-std=c++20','-O3','-DNDEBUG','-DDEATHWARD_ASSET_DIR="'+str(root/'assets')+'"','-I'+str(root/'src'),'-I'+str(root/'build'),'-I'+str(root/'build/_deps/raylib-src/src'),'-c',str(source),'-o',str(obj)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
 return obj
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:objects=list(pool.map(compile_old,names))
subprocess.run(['ar','r',str(lib),*map(str,objects)],check=True)
results={}
for name,source in [('seed153-parent',r/'seed153-diagnostic.cpp'),('tuff-parent',root/'tests/segmented_boss_tests.cpp')]:
 with (r/(name+'-build.log')).open('w') as log:subprocess.run(['c++','-std=c++20','-O1','-I'+str(root/'src'),'-I'+str(root/'build/_deps/raylib-src/src'),str(source),str(lib),'-o',str(w/name)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
 with (r/(name+'.log')).open('w') as log:p=subprocess.run([str(w/name)],cwd=root,stdout=log,stderr=subprocess.STDOUT)
 results[name]={'exit':p.returncode,'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest()}
(r/'parent-verification.json').write_text(json.dumps({'parent':parent,'replaced_objects':names,'results':results},indent=2)+'\n')
print(results,flush=True)
