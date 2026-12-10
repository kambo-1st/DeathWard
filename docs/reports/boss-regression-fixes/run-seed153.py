from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent;w=Path('/tmp/deathward-boss-regression-fixes')
with (r/'seed153-build.log').open('w') as log:subprocess.run(['c++','-std=c++20','-O1','-I'+str(root/'src'),'-I'+str(root/'build/_deps/raylib-src/src'),str(r/'seed153-diagnostic.cpp'),str(root/'build/libdeathward_core.a'),'-o',str(w/'seed153')],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
with (r/'seed153.log').open('w') as log:p=subprocess.run([str(w/'seed153')],cwd=root,stdout=log,stderr=subprocess.STDOUT)
print(p.returncode,flush=True)
