#!/usr/bin/env python3
"""Check vegetation, selective native weather, camera matching and preserved timing."""
import csv,hashlib,json,re,subprocess
from pathlib import Path
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).parent;WORK=ROOT/'artifacts/trailer-weather-cut';REPORT=ROOT/'docs/reports/trailer-weather-cut'
config=json.loads((HERE/'edit.json').read_text());old=json.loads((ROOT/'trailer/action-cut/edit.json').read_text())
protected=json.loads((ROOT/'docs/reports/trailer-fort-cut/protected-inputs.json').read_text())
for f,sha in protected.items():assert hashlib.sha256((ROOT/f).read_bytes()).hexdigest()==sha,f
prior=json.loads((ROOT/'docs/reports/trailer-action-cut/verification.json').read_text());assert hashlib.sha256((ROOT/old['output']).read_bytes()).hexdigest()==prior['video_sha256']
rows=lambda p:list(csv.DictReader(p.open()))
origins={s['take']:ROOT/s['source_root']/s['take'] for s in old['shots'] if 'take' in s}
records=[]
for take in json.loads((HERE/'takes.json').read_text())['takes']:
 name=take['name'];p=WORK/name;meta=json.loads((p/'capture.json').read_text());trace=rows(p/'trace.csv');original=rows(origins[name]/'trace.csv');visual=rows(p/'visual.csv')
 assert meta['capture_returncode']==meta['encoder_returncode']==0 and len(trace)==len(original)==take['seconds']*30
 # The older treasure trace lacks later diagnostic columns. Compare all common fields.
 common=set(trace[0])&set(original[0]);assert all(all(a[k]==b[k] for k in common) for a,b in zip(trace,original)),name
 assert (p/'events.csv').read_bytes()==(origins[name]/'events.csv').read_bytes(),name
 assert len(visual)==len(trace) and all(int(v['vegetation_percent'])==300 and int(v['vegetation_instances'])>0 for v in visual)
 assert 'CLEAN_CAPTURE' in (p/'capture.log').read_text() and 'FAIL ' not in (p/'capture.log').read_text()
 records.append({'take':name,'frames':len(trace),'vegetation_percent':300,'vegetation_instances':int(visual[-1]['vegetation_instances']),'gameplay_and_sound_timing_unchanged':True})
reference=rows(WORK/'red-bees/visual.csv')[0]
for name in ('train','fort-merchant','camp'):
 p=WORK/name;meta=json.loads((p/'capture.json').read_text());trace=rows(p/'trace.csv');visual=rows(p/'visual.csv')
 assert meta['capture_returncode']==meta['encoder_returncode']==0 and len(trace)==len(visual)==90
 assert all(r['walkable']=='1' and r['draw_state_unchanged']=='1' for r in trace)
 for r in visual:
  assert int(r['vegetation_percent'])==300
  assert all(abs(float(r[k])-float(reference[k]))<.0002 for k in ('offset_x','offset_y','offset_z','fovy'))
 # Same ordinary walk and animation trajectory; only framing is changed.
 original=rows(origins[name]/'trace.csv')[:len(trace)]
 assert trace==original,name
sounds=json.loads((WORK/'edit/sound-events.json').read_text());focus=[e for e in sounds if e['focus']]
start=0;storm_shots=[]
for s,before in zip(config['shots'],old['shots']):
 for k in ('name','take','frames','in_frame','action_anchor','focus_event'):assert s.get(k)==before.get(k),k
 if 'take' in s:
  p=WORK/s['take'];end=s['in_frame']+s['frames'];trace=rows(p/'trace.csv');assert end<=len(trace) and all(int(r['hp'])>0 for r in trace[s['in_frame']:end])
  if 'scene' in s:assert s['crop_zoom']==1.04
  else:
   visual=rows(p/'visual.csv')[s['in_frame']:end]
   if 'dust_storm' in s:
    assert all(abs(float(r['storm'])-.85)<.0001 for r in visual)
    storm_shots.append({'name':s['name'],'start':start/30,'seconds':s['frames']/30,'strength':.85})
   else:assert all(float(r['storm'])==0 for r in visual),s['name']
  if 'focus_event' in s:
   a=s['action_anchor'];matches=[e for e in focus if e['take']==s['take'] and e['kind']==a['kind'] and abs(e['source_time']-a['source_event_seconds'])<.0002]
   assert len(matches)==1 and abs(matches[0]['timeline_time']-a['musical_accent_seconds'])<1/48000
 start+=s['frames']
assert start==900 and len(storm_shots)==3 and len(focus)==23 and sum(s.get('take')=='boar' for s in config['shots'])==1
video=ROOT/config['output'];frames,seconds=imageio_ffmpeg.count_frames_and_secs(str(video));assert frames==900 and abs(seconds-30)<.04
reader=imageio_ffmpeg.read_frames(str(video));metadata=next(reader);reader.close();assert tuple(metadata['size'])==(1920,1080) and abs(metadata['fps']-30)<.01
r=subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(),'-hide_banner','-i',str(video),'-map','0:v','-map','0:a','-af','loudnorm=I=-16:TP=-1.5:LRA=11:print_format=json','-f','null','-'],capture_output=True,text=True);assert r.returncode==0
(REPORT/'decode.log').write_text(r.stderr);levels=json.loads(re.findall(r'\{[^{}]+\}',r.stderr)[-1]);assert float(levels['input_tp'])<=-1 and abs(float(levels['input_i'])+16)<1 and '48000 Hz, stereo' in r.stderr
summary={'status':'technical checks passed; human review pending','seconds':seconds,'frames':frames,'resolution':list(metadata['size']),'vegetation_percent':300,'gameplay_captures':records,'storm_shots':storm_shots,'hub_camera':json.loads((HERE/'scenes.json').read_text())['camera_reference'],'authored_hub_plants':'Original authored placements; the procedural vegetation density control applies to canyon scenery.','boar_appearances':1,'picture_shots':len(config['shots']),'action_timing_unchanged':True,'aligned_focus_sounds':len(focus),'protected_files_verified':len(protected),'previous_movie_unchanged':True,'integrated_lufs':float(levels['input_i']),'true_peak_db':float(levels['input_tp']),'video_sha256':hashlib.sha256(video.read_bytes()).hexdigest()}
(REPORT/'verification.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
