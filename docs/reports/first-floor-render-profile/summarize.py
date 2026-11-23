from pathlib import Path
import csv,hashlib,json,re,statistics
report=Path(__file__).resolve().parent
baseline=json.loads((report.parent/'first-floor-performance/results.json').read_text())
build=json.loads((report/'build.json').read_text())
results=[]
for scene,label in [('crowded','detail-2'),('crowded','detail-3'),('crowded','detail-4'),('entrance','detail-1'),('crowded','control-1'),('crowded','control-2')]:
 tag=scene+'-'+label
 manifest=json.loads((report/(tag+'.json')).read_text());assert manifest['returncode']==0,tag
 frames=list(csv.DictReader((report/(tag+'.csv')).open()));samples=[r for r in frames if r['phase']=='sample'];assert len(samples)==360
 log=(report/(tag+'.log')).read_text()
 end=dict(re.findall(r'(\w+)=([^\s]+)',next(l for l in log.splitlines() if l.startswith('PERF_COMPLETE'))))
 original=next(r for r in baseline['runs'] if r['scene']==scene)
 assert end['final_state']==original['final_state'],(tag,'gameplay differs from accepted baseline')
 assert end['error_empty']==end['preset_unchanged']==end['warmup_state_unchanged']=='1',tag
 result={'name':tag,'scene':scene,'control':'control' in label,'mean_frame_ms':statistics.mean(float(r['total_ms']) for r in samples),'mean_update_ms':statistics.mean(float(r['update_ms']) for r in samples),'mean_draw_submit_ms':statistics.mean(float(r['draw_submit_ms']) for r in samples),'mean_present_tail_ms':statistics.mean(float(r['present_tail_ms']) for r in samples),'first_frame_ms':float(frames[0]['total_ms']),'gameplay_matches_baseline':True,'frame_csv_sha256':hashlib.sha256((report/(tag+'.csv')).read_bytes()).hexdigest()}
 profile=report/(tag+'.csv.profile.csv')
 if profile.exists():
  assert manifest['binary_sha256']==build['binary_sha256'],tag
  data=list(csv.DictReader(profile.open()))
  groups={}
  for r in data:groups.setdefault(r['tag'],[]).append(r)
  result['stages']={}
  for name,rows in groups.items():
   first=next(r for r in rows if r['frame']=='0');sample=[r for r in rows if r['phase']=='sample'];assert len(sample)==360
   result['stages'][name]={'first_ms':float(first['ms']),'first_calls':int(first['calls']),'mean_ms':statistics.mean(float(r['ms']) for r in sample),'mean_calls':statistics.mean(int(r['calls']) for r in sample)}
  sample=[r for r in data if r['tag']=='pose' and r['phase']=='sample']
  result['mean_skin_vertices']=statistics.mean(int(r['skin_vertices']) for r in sample)
  result['mean_upload_bytes']=statistics.mean(int(r['upload_bytes']) for r in sample)
  result['profile_csv_sha256']=hashlib.sha256(profile.read_bytes()).hexdigest()
 results.append(result)
crowded=[r for r in results if r['scene']=='crowded' and not r['control']]
medians={tag:{key:statistics.median(r['stages'][tag][key] for r in crowded) for key in ['first_ms','first_calls','mean_ms','mean_calls']} for tag in crowded[0]['stages']}
summary={'commit':build['commit'],'runs':results,'crowded_stage_medians':medians,'all_gameplay_matches_baseline':True,'median_skin_vertices':statistics.median(r['mean_skin_vertices'] for r in crowded),'median_upload_bytes':statistics.median(r['mean_upload_bytes'] for r in crowded),'profiled_mean_frame_ms':statistics.median(r['mean_frame_ms'] for r in crowded),'control_mean_frames_ms':[r['mean_frame_ms'] for r in results if r['control']],'scope':'Inclusive CPU wall-clock scopes; driver/GPU waits can occur inside API calls. No GPU timer queries or production optimizations.'}
startup={}
for name in ['crowded-startup-1','crowded-startup-sync']:
 if not (report/(name+'.json')).exists():continue
 manifest=json.loads((report/(name+'.json')).read_text());assert manifest['returncode']==0
 log=(report/(name+'.log')).read_text()
 end=dict(re.findall(r'(\w+)=([^\s]+)',next(l for l in log.splitlines() if l.startswith('PERF_COMPLETE'))))
 assert end['final_state']==next(r for r in baseline['runs'] if r['scene']=='crowded')['final_state']
 startup[name]={'calls':[dict(re.findall(r'(\w+)=([^\s]+)',l)) for l in log.splitlines() if l.startswith('STARTUP_CALL')],'gameplay_matches_baseline':True,'binary_sha256':manifest['binary_sha256']}
summary['startup_diagnostic']=startup
for name,sha in build['source_sha256'].items():assert hashlib.sha256((report.parents[2]/name).read_bytes()).hexdigest()==sha,name
assert hashlib.sha256((report.parents[2]/'build/deathward').read_bytes()).hexdigest()==build['production_binary_sha256']
summary['production_unchanged']=True
(report/'results.json').write_text(json.dumps(summary,indent=2)+'\n')
for mode in ['mean_ms','first_ms']:
 print(mode)
 for tag,r in sorted(medians.items(),key=lambda t:-t[1][mode])[:20]:print(tag,round(r[mode],3),'calls',round(r['mean_calls'] if mode=='mean_ms' else r['first_calls'],2))
print('profiled frame',summary['profiled_mean_frame_ms'],'controls',summary['control_mean_frames_ms'])
