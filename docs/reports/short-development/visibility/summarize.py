from pathlib import Path
import csv,json,statistics,datetime
from zoneinfo import ZoneInfo
report=Path(__file__).resolve().parent
runs=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/short-dev-visibility/runs')
def mean(v):return statistics.mean(v) if v else None
def percentile(v,p):
    v=sorted(v);return v[min(len(v)-1,int((len(v)-1)*p))] if v else None
results={}
for path in sorted(runs.glob('*.json')):
    meta=json.loads(path.read_text());name=path.stem
    allRows=list(csv.DictReader(path.with_suffix('.csv').open()))
    sample=[r for r in allRows if r['phase']=='sample' and float(r['hp'])>0]
    tags={}
    for r in sample:
        t=tags.setdefault(r['tag'],{'ms':[],'calls':[]})
        t['ms'].append(float(r['ms']));t['calls'].append(int(r['calls']))
    summary={tag:{'mean_ms':mean(v['ms']),'median_ms':percentile(v['ms'],.5),'p95_ms':percentile(v['ms'],.95),'mean_calls':mean(v['calls'])} for tag,v in tags.items()}
    frames=[r for r in sample if r['tag']=='frame']
    warm=sum(float(r['ms']) for r in allRows if r['tag']=='frame' and r['phase']=='warmup')
    start=meta['utc_start_ms']+warm;end=start+sum(float(r['ms']) for r in frames)
    cpu=[]
    cpuRows=list(csv.DictReader(path.with_suffix('.cpu.csv').open()))
    for a,b in zip(cpuRows,cpuRows[1:]):
        ta,tb=float(a['utc_ms']),float(b['utc_ms'])
        if ta>=start and tb<=end and tb>ta:cpu.append((float(b['process_cpu_ms'])-float(a['process_cpu_ms']))/(tb-ta)*100)
    gpu=[]
    for r in csv.DictReader(path.with_suffix('.gpu.csv').open()):
        try:
            stamp=datetime.datetime.strptime(r['timestamp'],'%Y/%m/%d %H:%M:%S.%f').replace(tzinfo=ZoneInfo('Europe/Berlin')).timestamp()*1000
            if start<=stamp<=end:
                gpu.append({k.strip():float(v.strip().split()[0]) for k,v in r.items() if k!='timestamp'})
        except (ValueError,TypeError):pass
    result={'metadata':meta,'valid_frames':len(frames),'mean_fps':1000/summary['frame']['mean_ms'],'scopes':summary,
        'frame_counters':{key:mean([float(r.get(key,0)) for r in frames]) for key in ('active_enemies','asset_enemies','projectiles','hp','skin_vertices','upload_bytes','cache_requests','cache_hits','deformations','cache_bytes','considered','retained','skipped','shadow_only')},
        'process_cpu_percent_of_one_core':mean(cpu),'gpu_during_samples':{k:mean([r[k] for r in gpu]) for k in gpu[0]} if gpu else {},'gpu_samples':len(gpu)}
    results[name]=result
(report/'results.json').write_text(json.dumps(results,indent=2)+'\n')
for name,r in results.items():
    t=r['scopes'];value=lambda key:round(t.get(key,{}).get('mean_ms',0),3)
    print(name, 'fps',round(r['mean_fps'],1),'frame',value('frame'),'update',value('update'),'render',value('renderer'),'pose',value('pose_sampling'),'GPU',value('gpu_frame_timeline'),'present',value('present'),'cpu%',round(r['process_cpu_percent_of_one_core'] or 0,1),'gpu%',r['gpu_during_samples'].get('utilization.gpu [%]'), 'actors',r['frame_counters']['asset_enemies'])
