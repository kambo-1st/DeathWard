from pathlib import Path
import shlex, subprocess, sys
root=Path(__file__).resolve().parents[3]
source=Path(sys.argv[1]).resolve()
build=root/'build'
work=Path('/tmp/deathward-regression-probes');work.mkdir(exist_ok=True)
flags={line.split(' = ',1)[0]:shlex.split(line.split(' = ',1)[1]) for line in (build/'CMakeFiles/deathward_charger_tests.dir/flags.make').read_text().splitlines() if ' = ' in line}
obj=work/(source.stem+'.o');binary=work/source.stem
subprocess.run(['/usr/bin/c++',*flags['CXX_DEFINES'],*flags['CXX_INCLUDES'],*flags['CXX_FLAGS'],'-O1','-I',str(root),'-c',str(source),'-o',str(obj)],cwd=root,check=True)
link=shlex.split((build/'CMakeFiles/deathward_charger_tests.dir/link.txt').read_text());link[link.index('CMakeFiles/deathward_charger_tests.dir/tests/charger_variant_tests.cpp.o')]=str(obj);link[link.index('-o')+1]=str(binary)
subprocess.run(link,cwd=build,check=True)
subprocess.run([str(binary),*sys.argv[2:]],cwd=root,check=True)
