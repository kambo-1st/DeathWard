#!/usr/bin/env python3
"""Build only the hub capture harness against the existing clean trailer renderer."""
from pathlib import Path
import shlex
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / 'build'
WORK = Path('/tmp/roughshod-fort-scenes-v2')
WORK.mkdir(exist_ok=True)
renderer = Path('/tmp/roughshod-weather-trailer/RendererCapture.o')
if not renderer.exists():
    subprocess.run(['python3', 'trailer/weather-cut/build_capture.py'], cwd=ROOT, check=True)
flags = {line.split(' = ', 1)[0]: shlex.split(line.split(' = ', 1)[1])
         for line in (BUILD / 'CMakeFiles/deathward.dir/flags.make').read_text().splitlines()
         if ' = ' in line}
obj = WORK / 'hub_capture.o'
with (WORK / 'build.log').open('w') as log:
    subprocess.run(['/usr/bin/c++', *flags['CXX_DEFINES'], *flags['CXX_INCLUDES'],
                    *flags['CXX_FLAGS'], '-O0', '-c', str(Path(__file__).with_name('hub_capture.cpp')),
                    '-o', str(obj)], stdout=log, stderr=subprocess.STDOUT, check=True)
    args = shlex.split((BUILD / 'CMakeFiles/deathward.dir/link.txt').read_text())
    args[args.index('CMakeFiles/deathward.dir/src/main.cpp.o')] = str(obj)
    args[args.index('CMakeFiles/deathward.dir/src/render/Renderer.cpp.o')] = str(renderer)
    args[args.index('-o') + 1] = str(WORK / 'hub_capture')
    subprocess.run(args, cwd=BUILD, stdout=log, stderr=subprocess.STDOUT, check=True)
print(WORK / 'hub_capture')
