"""Run one isolated native main-loop performance slice with a fresh test save."""
from pathlib import Path
import datetime, hashlib, json, os, platform, subprocess, sys, tempfile, time
root=Path(__file__).resolve().parents[3]
report=Path(__file__).resolve().parent
name=sys.argv[1]
if name not in ('entrance','ordinary','crowded'): raise SystemExit('choose entrance, ordinary, crowded')
repeat=sys.argv[2] if len(sys.argv)>2 else 'pilot'
tag=f'{name}-{repeat}'
log=report/(tag+'.log');csv=report/(tag+'.csv')
if log.exists() or csv.exists(): raise SystemExit('Refusing to overwrite measurement '+tag)
config={'entrance':['--seed','2'],'ordinary':['--seed','2','--review-source-room','704'],'crowded':['--seed','207','--review-source-room','414']}[name]
work=Path(tempfile.mkdtemp(prefix='deathward-perf-'+tag+'-'))
preset=root/'docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json'
binary=Path('/tmp/deathward-first-floor-performance/deathward-performance')
cmd=[str(binary),'--expedition','--mute','--save',str(work/'campaign.save'),'--balance-preset',str(preset),*config]
env=os.environ.copy();env['DW_FLOOR_PERF_CSV']=str(csv)

def gpu():
 p=subprocess.run(['/usr/lib/wsl/lib/nvidia-smi','--query-gpu=name,driver_version,utilization.gpu,utilization.memory,power.draw,clocks.gr,memory.used,temperature.gpu','--format=csv'],text=True,capture_output=True)
 return {'returncode':p.returncode,'stdout':p.stdout.strip(),'stderr':p.stderr.strip()}

manifest={'command':cmd,'environment':{k:env.get(k) for k in ['DISPLAY','WAYLAND_DISPLAY','LIBGL_ALWAYS_SOFTWARE','MESA_D3D12_DEFAULT_ADAPTER_NAME','vblank_mode']},'binary_sha256':hashlib.sha256(binary.read_bytes()).hexdigest(),'preset_sha256':hashlib.sha256(preset.read_bytes()).hexdigest(),'platform':platform.platform(),'started_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'gpu_before':gpu(),'default_visual_settings':{'vegetation':100,'ground_detail':True,'canyon_river':True},'sample_dt':1/60,'warmup_frames':120,'sample_frames':360,'workload':name}
with log.open('w') as f:
 start=time.monotonic()
 p=subprocess.run(cmd,cwd=root,env=env,stdout=f,stderr=subprocess.STDOUT)
manifest.update(returncode=p.returncode,elapsed_seconds=time.monotonic()-start,gpu_after=gpu())
(report/(tag+'.json')).write_text(json.dumps(manifest,indent=2)+'\n')
for line in log.read_text().splitlines():
 if 'PERF_' in line or 'Renderer:' in line or line.startswith('DeathWard:'):print(line)
if p.returncode:raise SystemExit(p.returncode)
assert csv.exists()
print('Recorded',tag)
