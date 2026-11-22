from pathlib import Path
import shlex, subprocess, sys

root = Path(__file__).resolve().parents[3]
report = Path(__file__).resolve().parent
build = root / 'build'
work = Path('/tmp/deathward-normal-model-review')
work.mkdir(exist_ok=True)
flags = {line.split(' = ', 1)[0]: shlex.split(line.split(' = ', 1)[1])
         for line in (build / 'CMakeFiles/deathward.dir/flags.make').read_text().splitlines()
         if ' = ' in line}
obj, binary = work / 'prepare.o', work / 'prepare'
with (report / 'prepare-build.log').open('w') as log:
    subprocess.run(['/usr/bin/c++', *flags['CXX_DEFINES'], *flags['CXX_INCLUDES'],
                    *flags['CXX_FLAGS'], '-O0', '-c', str(report / 'prepare-normal.cpp'), '-o', str(obj)],
                   cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
    link = shlex.split((build / 'CMakeFiles/deathward.dir/link.txt').read_text())
    link[link.index('CMakeFiles/deathward.dir/src/main.cpp.o')] = str(obj)
    link[link.index('-o') + 1] = str(binary)
    subprocess.run(link, cwd=build, stdout=log, stderr=subprocess.STDOUT, check=True)
with (report / 'prepare.log').open('w') as log:
    subprocess.run([str(binary), *sys.argv[1:]], cwd=root,
                   stdout=log, stderr=subprocess.STDOUT, check=True)
