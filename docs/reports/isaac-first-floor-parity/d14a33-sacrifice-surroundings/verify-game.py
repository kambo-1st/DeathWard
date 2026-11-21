from pathlib import Path
import shlex, subprocess, sys
root=Path.cwd(); build=root/'build'
Path('/tmp/deathward-sacrifice-layout').mkdir(exist_ok=True)
vals={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in l}
report=root/'docs/reports/isaac-first-floor-parity/d14a33-sacrifice-surroundings'; obj=Path('/tmp/deathward-sacrifice-layout/auto-game-review.o')
with open('/tmp/deathward-sacrifice-layout/auto-game-build.log','w') as log:
 subprocess.run(['/usr/bin/c++',*vals['CXX_DEFINES'],*vals['CXX_INCLUDES'],*vals['CXX_FLAGS'],'-g','-O0','-c',str(report/'game-review.cpp'),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 args=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text());args[args.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);args[args.index('-o')+1]='/tmp/deathward-sacrifice-layout/auto-game-review'
 subprocess.run(args,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
with open('/tmp/deathward-sacrifice-layout/auto-game-review.log','w') as log:
 subprocess.run(['/tmp/deathward-sacrifice-layout/auto-game-review',*sys.argv[1:]],stdout=log,stderr=subprocess.STDOUT,check=True)
