from pathlib import Path
import shlex, subprocess, sys
root=Path(__file__).resolve().parents[3];report=Path(__file__).resolve().parent
work=Path('/tmp/deathward-surgeon-removal');work.mkdir(exist_ok=True)
target=root/'build/CMakeFiles/deathward_expedition_economy_tests.dir'
flags={line.split(' = ',1)[0]:shlex.split(line.split(' = ',1)[1]) for line in (target/'flags.make').read_text().splitlines() if ' = ' in line}
obj=work/'geometry.o';binary=work/'geometry'
with (report/'geometry-build.log').open('w') as log:
 subprocess.run(['/usr/bin/c++',*flags['CXX_DEFINES'],*flags['CXX_INCLUDES'],*flags['CXX_FLAGS'],'-O0','-c',str(report/'geometry.cpp'),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 link=shlex.split((target/'link.txt').read_text());link[link.index('CMakeFiles/deathward_expedition_economy_tests.dir/tests/expedition_economy_tests.cpp.o')]=str(obj);link[link.index('-o')+1]=str(binary)
 subprocess.run(link,cwd=root/'build',stdout=log,stderr=subprocess.STDOUT,check=True)
with (report/('geometry-'+sys.argv[1]+'.txt')).open('w') as log:
 subprocess.run([str(binary)],cwd=root,stdout=log,check=True)
