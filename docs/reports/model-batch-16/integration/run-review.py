# Historical surgeon integration harness; requires the preserved pre-removal implementation.
from pathlib import Path
import shlex, subprocess, sys
root=Path.cwd(); build=root/'build'; report=root/'docs/reports/model-batch-16/integration'
work=Path('/tmp/deathward-surgeon-models-review');work.mkdir(exist_ok=True)
name='game-review'
vals={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in l}
obj=work/(name+'.o'); binary=work/name
with (work/(name+'-build.log')).open('w') as log:
 subprocess.run(['/usr/bin/c++',*vals['CXX_DEFINES'],*vals['CXX_INCLUDES'],*vals['CXX_FLAGS'],'-O0','-c',str(report/(name+'.cpp')),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 args=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text());args[args.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);args[args.index('-o')+1]=str(binary)
 subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
mode=sys.argv[1].lstrip('-') if len(sys.argv)>1 and sys.argv[1].startswith('--') else ''
with (report/(name+('-'+mode if mode else '')+'.log')).open('w') as log:
 subprocess.run([str(binary),*sys.argv[1:]],stdout=log,stderr=subprocess.STDOUT,check=True)
