"""Run the existing economy input cases against the freshly built game objects."""
from pathlib import Path
import shlex, subprocess
root=Path(__file__).resolve().parents[3];report=Path(__file__).resolve().parent
work=Path('/tmp/deathward-surgeon-removal');work.mkdir(exist_ok=True)
target=root/'build/CMakeFiles/deathward.dir'
flags={line.split(' = ',1)[0]:shlex.split(line.split(' = ',1)[1]) for line in (target/'flags.make').read_text().splitlines() if ' = ' in line}
obj=work/'input.o';binary=work/'input'
with (report/'input-build.log').open('w') as log:
 subprocess.run(['/usr/bin/c++',*flags['CXX_DEFINES'],*flags['CXX_INCLUDES'],*flags['CXX_FLAGS'],'-O0','-c',str(root/'tests/input_tests.cpp'),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 link=shlex.split((target/'link.txt').read_text());link[link.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);link[link.index('-o')+1]=str(binary)
 subprocess.run(link,cwd=root/'build',stdout=log,stderr=subprocess.STDOUT,check=True)
with (report/'input.log').open('w') as log:
 subprocess.run([str(binary),'--economy-only'],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
