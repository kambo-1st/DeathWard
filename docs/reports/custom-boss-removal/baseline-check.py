from pathlib import Path
import concurrent.futures,io,shlex,shutil,subprocess,tarfile
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
w=Path('/tmp/deathward-custom-boss-removal/baseline');w.mkdir(parents=True,exist_ok=True)
with tarfile.open(fileobj=io.BytesIO(subprocess.check_output(['git','archive','d843d54b','src','tests'],cwd=root))) as archive:archive.extractall(w)
f={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (root/'build/CMakeFiles/deathward_core.dir/flags.make').read_text().splitlines() if ' = ' in l}
flags=[*f['CXX_DEFINES'],*f['CXX_INCLUDES'],*f['CXX_FLAGS']]
flags=[str('-I'+str(w/'src')) if v=='-I'+str(root/'src') else v for v in flags]
changed=subprocess.check_output(['git','diff','--name-only','d843d54b','--','src/combat','src/content','src/world'],cwd=root,text=True).splitlines()
sources=[v for v in changed if v.endswith('.cpp')]
def compile(name):
 obj=w/(Path(name).name+'.o')
 with (w/(Path(name).name+'.log')).open('w') as log:subprocess.run(['/usr/bin/c++',*flags,'-O1','-c',str(w/name),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 return obj
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:objects=list(pool.map(compile,sources))
lib=w/'libdeathward_core.a';shutil.copy2(root/'build/libdeathward_core.a',lib)
subprocess.run(['ar','r',str(lib),*map(str,objects)],check=True)
# Retain the original controller, original fixture and original starting-kit bot.
original=(w/'tests/monster_boss_tests.cpp').read_text()
original=original[:original.index('int main()')]+"int main(){try{startingKit();}catch(const std::exception &e){std::cerr<<e.what()<<std::endl;return 1;}}"+chr(10)
(w/'peep-baseline.cpp').write_text(original)
subprocess.run(['/usr/bin/c++',*flags,'-O1',str(w/'peep-baseline.cpp'),str(lib),'-o',str(w/'peep-baseline')],check=True)
p=subprocess.run([str(w/'peep-baseline')],cwd=root,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
(r/'peep-baseline.log').write_text(p.stdout);(r/'peep-baseline.exit').write_text(str(p.returncode))
print('Parent Peep starting-kit result:',p.returncode,p.stdout,flush=True)
