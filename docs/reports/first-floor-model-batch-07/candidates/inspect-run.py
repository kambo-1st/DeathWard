from pathlib import Path
import shlex, subprocess

root = Path(__file__).resolve().parents[4]
build = root / 'build'
report = Path(__file__).resolve().parent
work = Path('/tmp/deathward-model-batch-07-inspect-render')
work.mkdir(exist_ok=True)
flags = {line.split(' = ', 1)[0]: shlex.split(line.split(' = ', 1)[1])
         for line in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in line}
obj, binary = work/'render.o', work/'render'
with (report/'inspect-build.log').open('w') as log:
    subprocess.run(['/usr/bin/c++', *flags['CXX_DEFINES'], *flags['CXX_INCLUDES'],
                    *flags['CXX_FLAGS'], '-O0', '-c', str(report/'inspect-render.cpp'), '-o', str(obj)],
                   cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
    link = shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text())
    link[link.index('CMakeFiles/deathward.dir/src/main.cpp.o')] = str(obj)
    link[link.index('-o')+1] = str(binary)
    subprocess.run(link, cwd=build, stdout=log, stderr=subprocess.STDOUT, check=True)
with (report/'inspect-render.log').open('w') as log:
    subprocess.run([str(binary)], cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
