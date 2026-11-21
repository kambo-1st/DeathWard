from pathlib import Path
import shlex, subprocess, sys
root=Path.cwd(); build=root/'build'; report=root/'docs/reports/isaac-first-floor-parity/d14a36-sacrifice-rocks-tnt'
work=Path('/tmp/deathward-sacrifice-destructibles');work.mkdir(exist_ok=True)
name=sys.argv[1] if len(sys.argv)>1 else 'game-review'
assert name in ('game-review','walkthrough')
vals={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in l}
obj=work/(name+'.o'); binary=work/name
with (work/(name+'-build.log')).open('w') as log:
 subprocess.run(['/usr/bin/c++',*vals['CXX_DEFINES'],*vals['CXX_INCLUDES'],*vals['CXX_FLAGS'],'-O0','-c',str(report/(name+'.cpp')),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 args=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text());args[args.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);args[args.index('-o')+1]=str(binary)
 subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
mode=sys.argv[2].lstrip('-') if len(sys.argv)>2 and sys.argv[2].startswith('--') else ''
with (report/(name+('-'+mode if mode else '')+'.log')).open('w') as log:
 subprocess.run([str(binary),*sys.argv[2:]],stdout=log,stderr=subprocess.STDOUT,check=True)
