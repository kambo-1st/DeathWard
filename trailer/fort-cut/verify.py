#!/usr/bin/env python3
"""Check exact runtime, fort navigation/render invariance, retained beat sync and audio."""
import csv,hashlib,json,re,subprocess
from pathlib import Path
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).resolve().parent
REPORT=ROOT/'docs/reports/trailer-fort-cut';WORK=ROOT/'artifacts/trailer-fort-cut'
config=json.loads((HERE/'edit.json').read_text());beats=json.loads((ROOT/'trailer/sync-cut/beats.json').read_text())
protected=json.loads((REPORT/'protected-inputs.json').read_text())
for file,expected in protected.items():
 assert hashlib.sha256((ROOT/file).read_bytes()).hexdigest()==expected,f'Protected input changed: {file}'
old=json.loads((ROOT/'docs/reports/trailer-sync-cut/verification.json').read_text())
assert hashlib.sha256((ROOT/'trailer/sync-cut/roughshod-synchronized.mp4').read_bytes()).hexdigest()==old['video_sha256']
fort=[]
for name in json.loads((HERE/'fort-shots.json').read_text())['shots']:
 path=WORK/name;meta=json.loads((path/'capture.json').read_text());trace=list(csv.DictReader((path/'trace.csv').open()))
 assert meta['capture_returncode']==meta['encoder_returncode']==0
 assert len(trace)==meta['frames']==120
 assert all(int(r['hp'])==6 and r['walkable']=='1' and r['draw_state_unchanged']=='1' for r in trace)
 assert 'original_scene=1 hud=0 helpers=0' in (path/'capture.log').read_text()
 displacement=((float(trace[-1]['x'])-float(trace[0]['x']))**2+(float(trace[-1]['z'])-float(trace[0]['z']))**2)**.5
 assert displacement>1,'Fort takes must include real walking, not a static screenshot'
 fort.append({'take':name,'frames':len(trace),'displacement':displacement,'original_scene':True,'all_frames_walkable':True,'render_state_unchanged':True})
start=0;ranges=[];anchors=[];fort_frames=0
sounds=json.loads((WORK/'edit/sound-events.json').read_text());focus=[e for e in sounds if e['focus']]
for i,s in enumerate(config['shots']):
 assert start==beats['cuts'][i]['frame'],'Existing musical cut points must remain'
 if 'take' in s:
  source=ROOT/s['source_root']/s['take'];trace=list(csv.DictReader((source/'trace.csv').open()));end=s['in_frame']+s['frames']
  assert end<=len(trace) and all(int(r['hp'])>0 for r in trace[s['in_frame']:end])
  frames,_=imageio_ffmpeg.count_frames_and_secs(str(source/'video.mp4'));assert end<=frames
  ranges.append({'name':s['name'],'take':s['take'],'timeline_start':start/30,'duration':s['frames']/30,'source_in':s['in_frame']/30})
  if s.get('scene'):fort_frames+=s['frames']
  if 'action_anchor' in s:
   a=s['action_anchor'];anchors.append(a)
   assert abs(a['visual_error_ms'])<=1000/60+.01 and a['cut_frame']==start
   assert abs((start+a['source_event_frame']-s['in_frame'])/30-a['visible_action_seconds'])<1e-8
   file='events.csv' if isinstance(a['kind'],int) else 'actions.csv'
   assert any(r['kind']==str(a['kind']) and abs(float(r['time'])-a['source_event_seconds'])<.0002 for r in csv.DictReader((source/file).open()))
   if 'focus_event' in s:
    matches=[r for r in focus if r['take']==s['take'] and r['kind']==a['kind'] and abs(r['source_time']-a['source_event_seconds'])<.0002]
    assert len(matches)==1 and abs(matches[0]['timeline_time']-a['musical_accent_seconds'])<1/48000
 start+=s['frames']
assert start==900 and len(anchors)==13 and len(focus)==10 and fort_frames==164
video=ROOT/config['output'];ff=imageio_ffmpeg.get_ffmpeg_exe()
frames,seconds=imageio_ffmpeg.count_frames_and_secs(str(video));assert frames==900 and abs(seconds-30)<.04
reader=imageio_ffmpeg.read_frames(str(video));metadata=next(reader);reader.close();assert tuple(metadata['size'])==(1920,1080) and abs(metadata['fps']-30)<.01
r=subprocess.run([ff,'-hide_banner','-i',str(video),'-map','0:v','-map','0:a','-af','loudnorm=I=-16:TP=-1.5:LRA=11:print_format=json','-f','null','-'],capture_output=True,text=True);assert r.returncode==0
(REPORT/'decode.log').write_text(r.stderr)
levels=json.loads(re.findall(r'\{[^{}]+\}',r.stderr)[-1]);assert float(levels['input_tp'])<=-1 and abs(float(levels['input_i'])+16)<1 and '48000 Hz, stereo' in r.stderr
summary={'status':'technical checks passed; human edit review pending','duration_seconds':seconds,'frames':frames,'resolution':list(metadata['size']),'fps':metadata['fps'],'fort_shots':fort,'fort_seconds':fort_frames/30,'picture_shots':len(config['shots']),'retained_action_anchors':len(anchors),'exactly_aligned_focus_sounds':len(focus),'max_action_error_ms':max(abs(a['visual_error_ms']) for a in anchors),'integrated_lufs':float(levels['input_i']),'true_peak_db':float(levels['input_tp']),'protected_files_verified':len(protected),'previous_movie_unchanged':True,'video_sha256':hashlib.sha256(video.read_bytes()).hexdigest(),'selected_ranges':ranges}
(REPORT/'verification.json').write_text(json.dumps(summary,indent=2)+'\n')
print('PASS: exactly30seconds /900frames /1080p;3original fort shots (5.47s);13retained action anchors;10aligned sound cues;protected inputs and previous movie unchanged')
