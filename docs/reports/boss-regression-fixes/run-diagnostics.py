from pathlib import Path
import concurrent.futures,subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent;w=Path('/tmp/deathward-boss-regression-fixes')
def run(name):
 with (r/(name+'-build.log')).open('w') as log:subprocess.run(['c++','-std=c++20','-O1','-I'+str(root/'src'),'-I'+str(root/'build/_deps/raylib-src/src'),str(r/(name+'.cpp')),str(root/'build/libdeathward_core.a'),'-o',str(w/name)],stdout=log,stderr=subprocess.STDOUT,check=True)
 with (r/(name+'.log')).open('w') as log:p=subprocess.run([str(w/name)],cwd=root,stdout=log,stderr=subprocess.STDOUT)
 print(name,p.returncode,flush=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,['route-diagnostic','peep-diagnostic']))
