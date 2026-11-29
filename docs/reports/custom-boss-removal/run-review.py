from pathlib import Path
import shlex,subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
work=Path('/tmp/deathward-custom-boss-removal');work.mkdir(exist_ok=True)
t=root/'build/CMakeFiles/deathward.dir';obj=work/'review.o';exe=work/'review'
f={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (t/'flags.make').read_text().splitlines() if ' = ' in l}
with (r/'game-build.log').open('w') as log:
 subprocess.run(['/usr/bin/c++',*f['CXX_DEFINES'],*f['CXX_INCLUDES'],*f['CXX_FLAGS'],'-O0','-c',str(r/'game-review.cpp'),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 link=shlex.split((t/'link.txt').read_text());link[link.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);link[link.index('-o')+1]=str(exe)
 subprocess.run(link,cwd=root/'build',stdout=log,stderr=subprocess.STDOUT,check=True)
with (r/'game-review.log').open('w') as log:subprocess.run([str(exe)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
with (r/'game-resume.log').open('w') as log:subprocess.run([str(exe),'--resume',(r/'review-save-path.txt').read_text().strip()],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
(r/'game.exit').write_text('0\n')
