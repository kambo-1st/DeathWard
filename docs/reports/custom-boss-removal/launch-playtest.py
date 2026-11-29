from pathlib import Path
import datetime,hashlib,json,shlex,subprocess,time
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
stamp=datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
w=Path('/tmp/deathward-custom-boss-removal');w.mkdir(exist_ok=True)
save=Path.home()/'.local/share/deathward/reviews/custom-boss-removal'/stamp/'campaign.save';save.parent.mkdir(parents=True)
t=root/'build/CMakeFiles/deathward.dir';obj=w/'prepare-playtest.o';exe=w/'prepare-playtest'
f={l.split(' = ',1)[0]:shlex.split(l.split(' = ',1)[1]) for l in (t/'flags.make').read_text().splitlines() if ' = ' in l}
with (r/'playtest-preparation.log').open('w') as log:
 subprocess.run(['c++',*f['CXX_DEFINES'],*f['CXX_INCLUDES'],*f['CXX_FLAGS'],'-O0','-c',str(r/'prepare-playtest.cpp'),'-o',str(obj)],stdout=log,stderr=subprocess.STDOUT,check=True)
 link=shlex.split((t/'link.txt').read_text());link[link.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj);link[link.index('-o')+1]=str(exe)
 subprocess.run(link,cwd=root/'build',stdout=log,stderr=subprocess.STDOUT,check=True)
 subprocess.run([str(exe),str(save)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
args=[str(root/'build/deathward'),'--expedition','--seed','42','--review-room','9','--mute','--save',str(save)]
with (r/'interactive.log').open('w') as log:p=subprocess.Popen(args,cwd=root,stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
time.sleep(4)
if p.poll() is not None:raise RuntimeError('Interactive process exited: '+str(p.returncode))
record=dict(date_utc=stamp,pid=p.pid,args=args,save=str(save),binary_sha256=hashlib.sha256((root/'build/deathward').read_bytes()).hexdigest(),seed=42,displayed_floor=1,displayed_room=9,boss='Monstro (owned boar)',health_half_hearts=6,god_mode=False,zoom=165,vegetation=250,helpers=False,paused=True,retry='same seed, same opening boss room',human_acceptance='pending')
(r/'interactive-launch.json').write_text(json.dumps(record,indent=2)+'\n');print(json.dumps(record),flush=True)
