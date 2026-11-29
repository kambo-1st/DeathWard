from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent;w=Path('/tmp/deathward-custom-boss-removal');b=w/'baseline'
for label,headers,lib in [('before',b/'src',b/'libdeathward_core.a'),('after',root/'src',root/'build/libdeathward_core.a')]:
 exe=w/('route-'+label)
 subprocess.run(['c++','-std=c++20','-O1','-I'+str(headers),'-I'+str(root/'build/_deps/raylib-src/src'),str(r/'route-witness.cpp'),str(lib),'-o',str(exe)],check=True)
 p=subprocess.run([str(exe)],cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
 (r/('route-'+label+'.log')).write_text(p.stdout);print(label,p.returncode,p.stdout,flush=True)
