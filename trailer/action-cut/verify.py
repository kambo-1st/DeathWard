#!/usr/bin/env python3
"""Validate the faster30s edit and its real scene/action sources."""
import csv,hashlib,json,re,subprocess
from pathlib import Path
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).parent
REPORT=ROOT/'docs/reports/trailer-action-cut';WORK=ROOT/'artifacts/trailer-action-cut'
config=json.loads((HERE/'edit.json').read_text());pacing=json.loads((HERE/'pacing.json').read_text())
protected=json.loads((ROOT/'docs/reports/trailer-fort-cut/protected-inputs.json').read_text())
for f,sha in protected.items():assert hashlib.sha256((ROOT/f).read_bytes()).hexdigest()==sha,f
for report,video in [('trailer-sync-cut','trailer/sync-cut/roughshod-synchronized.mp4'),('trailer-fort-cut','trailer/fort-cut/roughshod-30s-fort.mp4'),('trailer-scene-cut','trailer/scene-cut/roughshod-30s-scenes.mp4')]:
 old=json.loads((ROOT/'docs/reports'/report/'verification.json').read_text());assert hashlib.sha256((ROOT/video).read_bytes()).hexdigest()==old['video_sha256']
capture_records=[]
for take in json.loads((HERE/'takes.json').read_text())['takes']:
 name=take['name'];p=WORK/name;meta=json.loads((p/'capture.json').read_text());rows=list(csv.DictReader((p/'trace.csv').open()))
 assert meta['capture_returncode']==meta['encoder_returncode']==0 and len(rows)==take['seconds']*30
 assert int(rows[0]['hp'])==6 and all(int(r['hp'])>0 for r in rows)
 assert 'CLEAN_CAPTURE skipped_warnings=' in (p/'capture.log').read_text() and 'FAIL ' not in (p/'capture.log').read_text()
 models=[]
 if 'stage' in take:
  layout=list(csv.DictReader((p/'room-layout.csv').open()));stage=json.loads((HERE/'rooms.json').read_text())['rooms'][take['stage']]
  actors=[r for r in layout if r['kind']=='enemy'];assert len(actors)==len(stage['actors']) and all(r['type']!='20' for r in actors)
  models=sorted({r['model'] for r in actors})
 capture_records.append({'take':name,'frames':len(rows),'models':models,'final_hp':int(rows[-1]['hp']),'kills':int(rows[-1]['kills'])})

sounds=json.loads((WORK/'edit/sound-events.json').read_text());focus=[e for e in sounds if e['focus']]
start=0;anchors=[];scene_takes=[]
for i,s in enumerate(config['shots']):
 assert start==pacing['cuts'][i]['frame']
 if 'take' in s:
  assert s['take'] not in ('fort-gate','fort-courtyard')
  source=ROOT/s['source_root']/s['take'];rows=list(csv.DictReader((source/'trace.csv').open()));end=s['in_frame']+s['frames'];assert 0<=s['in_frame']<end<=len(rows)
  assert all(int(r['hp'])>0 for r in rows[s['in_frame']:end])
  if 'scene' in s:scene_takes.append(s['take'])
  if 'action_anchor' in s:
   a=s['action_anchor'];anchors.append(a);assert abs(a['visual_error_ms'])<=1000/60+.01 and a['cut_frame']==start
   assert abs((start+a['source_event_frame']-s['in_frame'])/30-a['visible_action_seconds'])<1e-8
   file='events.csv' if isinstance(a['kind'],int) else 'actions.csv'
   assert any(r['kind']==str(a['kind']) and abs(float(r['time'])-a['source_event_seconds'])<.0002 for r in csv.DictReader((source/file).open()))
   if 'focus_event' in s:
    matches=[e for e in focus if e['take']==s['take'] and e['kind']==a['kind'] and abs(e['source_time']-a['source_event_seconds'])<.0002]
    assert len(matches)==1 and abs(matches[0]['timeline_time']-a['musical_accent_seconds'])<1/48000
 start+=s['frames']
assert start==900 and len(anchors)==24 and len(focus)==23 and scene_takes==['train','fort-merchant','camp']
boar_shots=[s for s in config['shots'] if s.get('take')=='boar'];assert len(boar_shots)==1
combat_takes={s['take'] for s in config['shots'] if 'take' in s and 'scene' not in s and s['take']!='treasure'}
encounters={('powder-yard' if t in ('demolition','crossfire') else t) for t in combat_takes};assert len(encounters)==8
video=ROOT/config['output'];frames,seconds=imageio_ffmpeg.count_frames_and_secs(str(video));assert frames==900 and abs(seconds-30)<.04
reader=imageio_ffmpeg.read_frames(str(video));metadata=next(reader);reader.close();assert tuple(metadata['size'])==(1920,1080) and abs(metadata['fps']-30)<.01
r=subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(),'-hide_banner','-i',str(video),'-map','0:v','-map','0:a','-af','loudnorm=I=-16:TP=-1.5:LRA=11:print_format=json','-f','null','-'],capture_output=True,text=True);assert r.returncode==0
(REPORT/'decode.log').write_text(r.stderr);levels=json.loads(re.findall(r'\{[^{}]+\}',r.stderr)[-1]);assert float(levels['input_tp'])<=-1 and abs(float(levels['input_i'])+16)<1 and '48000 Hz, stereo' in r.stderr
summary={'status':'technical checks passed; human pacing and listening review pending','seconds':seconds,'frames':frames,'resolution':list(metadata['size']),'fps':metadata['fps'],'picture_shots':len(config['shots']),'boar_appearances':len(boar_shots),'boar_seconds':boar_shots[0]['frames']/30,'distinct_combat_encounters':sorted(encounters),'new_captures':capture_records,'scene_takes':scene_takes,'fort_establishing_shots':0,'live_shot_duration_range':[pacing['live_shot_duration_min'],pacing['live_shot_duration_max']],'action_anchors':len(anchors),'aligned_focus_sounds':len(focus),'integrated_lufs':float(levels['input_i']),'true_peak_db':float(levels['input_tp']),'protected_inputs_verified':len(protected),'earlier_movies_unchanged':True,'video_sha256':hashlib.sha256(video.read_bytes()).hexdigest()}
(REPORT/'verification.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
