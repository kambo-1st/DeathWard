from pathlib import Path
import subprocess,shlex
root=Path(__file__).resolve().parents[2];build=root/'build';work=Path('/tmp/roughshod-dynamic-trailer');work.mkdir(exist_ok=True)
vals={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in l}
obj=work/'capture.o';binary=work/'capture'
with (work/'build.log').open('w') as log:
 subprocess.run(['/usr/bin/c++',*vals['CXX_DEFINES'],*vals['CXX_INCLUDES'],*vals['CXX_FLAGS'],'-O0','-c',str(Path(__file__).with_name('capture.cpp')),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 args=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text());args[args.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);args[args.index('-o')+1]=str(binary)
 subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
print(binary)
