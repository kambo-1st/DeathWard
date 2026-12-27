from pathlib import Path
import os,subprocess,sys,shlex,concurrent.futures
s=Path(os.environ['TMPDIR'])
files=Path("build/CMakeFiles/deathward.dir")
flags=[f for line in (files/'flags.make').read_text().splitlines() if line.startswith(('CXX_DEFINES =','CXX_INCLUDES =')) for f in shlex.split(line.split(' = ',1)[1])]
def compile(source):
 src=s/source
 obj=s/(src.stem+'.o')
 subprocess.run(['c++','-std=c++20','-O1','-DNDEBUG','-I'+str(s),*flags,'-Itests','-Ibuild','-Ibuild/override-deps/json-3.11.3/include','-c',str(src),'-o',str(obj)],check=True)
with concurrent.futures.ThreadPoolExecutor(4) as ex: list(ex.map(compile,sys.argv[1:]))
link=shlex.split((files/'link.txt').read_text())
link[3]=str(s/'scenes.o')
for stem in ["CanyonScene","WesternScene"]:
 link[link.index("CMakeFiles/deathward.dir/src/render/"+stem+".cpp.o")]=str(s/(stem+".o"))
link.insert(4,str(s/"bridges.o"))

link[link.index('-o')+1]=str(s/'review')
subprocess.run(link,cwd='build',check=True)
