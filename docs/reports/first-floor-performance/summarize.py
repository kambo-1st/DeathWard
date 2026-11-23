from pathlib import Path
import csv,hashlib,json,re,statistics
report=Path(__file__).resolve().parent
build=json.loads((report/'build.json').read_text())
rows=[]

def quantile(values,fraction):
 values=sorted(values)
 return values[int((len(values)-1)*fraction)]

for scene in ['entrance','ordinary','crowded']:
 for repeat in [1,2,3]:
  tag=f'{scene}-{repeat}'
  manifest=json.loads((report/(tag+'.json')).read_text())
  assert manifest['returncode']==0,tag
  assert manifest['binary_sha256']==build['binary_sha256'],tag
  allframes=list(csv.DictReader((report/(tag+'.csv')).open()))
  warm=[r for r in allframes if r['phase']=='warmup'];frames=[r for r in allframes if r['phase']=='sample']
  assert len(warm)==120 and len(frames)==360,tag
  values=[float(r['total_ms']) for r in frames]
  log=(report/(tag+'.log')).read_text()
  setup=dict(re.findall(r'(\w+)=([^\s]+)',next(l for l in log.splitlines() if l.startswith('PERF_SETUP'))))
  end=dict(re.findall(r'(\w+)=([^\s]+)',next(l for l in log.splitlines() if l.startswith('PERF_COMPLETE'))))
  assert end['error_empty']==end['preset_unchanged']==end['warmup_state_unchanged']=='1',tag
  assert min(float(r['hp']) for r in frames)>0,tag
  assert scene=='entrance' or int(end['shots'])>0,tag
  renderer=next(l.split('Renderer:',1)[1].strip() for l in log.splitlines() if 'Renderer:' in l)
  rows.append({'scene':scene,'repeat':repeat,'mean_ms':statistics.mean(values),'p50_ms':quantile(values,.5),'p95_ms':quantile(values,.95),'p99_ms':quantile(values,.99),'max_ms':max(values),'equivalent_fps':1000/statistics.mean(values),'frames_over_16_67_percent':100*sum(v>1000/60 for v in values)/len(values),'mean_update_ms':statistics.mean(float(r['update_ms']) for r in frames),'mean_draw_submit_ms':statistics.mean(float(r['draw_submit_ms']) for r in frames),'mean_present_tail_ms':statistics.mean(float(r['present_tail_ms']) for r in frames),'first_frame_ms':float(warm[0]['total_ms']),'setup_ms':float(setup['setup_ms']),'room':int(setup['room']),'seed':int(setup['seed']),'min_enemies':min(int(r['enemies']) for r in frames),'max_enemies':max(int(r['enemies']) for r in frames),'max_projectiles':max(int(r['projectiles']) for r in frames),'player_shots':int(end['shots']),'remaining_half_hearts':float(end['hp']),'initial_state':setup['initial_state'],'final_state':end['final_state'],'renderer':renderer,'csv_sha256':hashlib.sha256((report/(tag+'.csv')).read_bytes()).hexdigest()})
scenes=[]
for scene in ['entrance','ordinary','crowded']:
 runs=[r for r in rows if r['scene']==scene]
 assert len(set(r['initial_state'] for r in runs))==1,(scene,'initial gameplay differs across repeats')
 assert len(set(r['final_state'] for r in runs))==1,(scene,'final gameplay differs across repeats')
 scenes.append({'scene':scene,'runs':3,'sample_frames':1080,**{k:statistics.median(r[k] for r in runs) for k in ['mean_ms','p50_ms','p95_ms','p99_ms','max_ms','equivalent_fps','frames_over_16_67_percent','mean_update_ms','mean_draw_submit_ms','mean_present_tail_ms','first_frame_ms','setup_ms']},'mean_ms_range':[min(r['mean_ms'] for r in runs),max(r['mean_ms'] for r in runs)],'gameplay_hashes_identical':True,'seed':runs[0]['seed'],'room':runs[0]['room'],'min_enemies':min(r['min_enemies'] for r in runs),'max_enemies':max(r['max_enemies'] for r in runs),'max_projectiles':max(r['max_projectiles'] for r in runs),'player_shots':runs[0]['player_shots'],'remaining_half_hearts':runs[0]['remaining_half_hearts']})
summary={'commit':build['base_commit'],'build_sha256':build['binary_sha256'],'resolution':[1440,900],'zoom_percent':165,'backend':rows[0]['renderer'],'runs':rows,'scene_medians':scenes,'scope':'Observed WSL2 native main-loop baseline under recorded background GPU activity. CPU wall-clock phases include graphics submission/presentation; not GPU timer queries. Fixed-dt short stationary slices, shooting through real keyboard path in encounters. No production changes.'}
(report/'results.json').write_text(json.dumps(summary,indent=2)+'\n')
with (report/'results.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print('| Scene | Mean ms | Equivalent FPS | P95 ms | Update / draw / present ms |')
print('|---|---:|---:|---:|---|')
for r in scenes:
 print(f"| {r['scene']} | {r['mean_ms']:.2f} | {r['equivalent_fps']:.1f} | {r['p95_ms']:.2f} | {r['mean_update_ms']:.2f} / {r['mean_draw_submit_ms']:.2f} / {r['mean_present_tail_ms']:.2f} |")
