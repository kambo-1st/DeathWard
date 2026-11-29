#!/usr/bin/env python3
"""A faster30s edit: real scene moments, 2–3 beat shots, original game speed."""
import csv,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).parent
config=json.loads((ROOT/'trailer/sync-cut/edit.json').read_text());accents=json.loads((ROOT/'trailer/sync-cut/music-accents.json').read_text())['accents'];bybeat={a['beat']:a for a in accents}
# name,take,duration in beats,real event kind,time,target accent offset,crop
plan=[
 ('Chain reaction','demolition',3,8,2.26667,0,1),
 ('Dodge the buffalo','stampede',2,4,1.35,1,1.04),
 ('Railway workers','train',2,None,8,0,1.03),
 ('Revolver report','crossfire',2,0,1.56667,1,1.08),
 ('Boar touches down','boar',3,'boss_landing',3.68333,1,1),
 ('Dodge the fuse','demolition',2,4,1.75,1,1.1),
 ('Claim the upgrade','treasure',2,9,1.01667,1,1.12),
 ('Explosive crossfire','crossfire',3,8,4.55,1,1.1),
 ('Merchant and cargo','fort-merchant',2,None,6,0,1.3),
 ('Charge escape','stampede',2,4,4.78333,1,1.08),
 ('Shoot the boar','boar',2,0,7.26667,1,1.05),
 ('Dodge the gunmen','crossfire',3,4,6.85,1,1.08),
 ('Settler camp','camp',2,None,5,0,1.12),
 ('Through the aftermath','demolition',2,4,5.4,1,1.06),
 ('Boss landing','boar',3,'boss_landing',12.2167,1,1.04),
 ('Close-range hit','stampede',2,5,7.96667,1,1.08),
 ('Last gunfight','crossfire',2,0,9.35,1,1.08),
 ('Clear the blast site','demolition',2,4,6.88333,1,1.05),
 ('Dodge the boss','boar',2,4,10.5333,1,1.06),
 ('Buffalo pursuit','stampede',2,4,2.86667,1,1.04),
 ('Gunman falls','crossfire',2,5,2.65,1,1.1),
 ('Revolver flash','demolition',2,0,7.51667,1,1.08),
 ('Heavy landing','boar',3,'boss_landing',15.9167,1,1.04),
 ('Turn and fire','stampede',2,0,9.35,1,1.08),
 ('Boss pressure','boar',2,0,13.5,1,1.06),
 ('Last dodge','crossfire',2,4,8.76667,1,1.08),
 ('Final shot','boar',2,0,17.1333,1,1.05),
]
shots=[];beat=0;anchors=[]
for i,(name,take,length,kind,time,offset,crop) in enumerate(plan):
 start=bybeat[beat]['frame'];end=bybeat[beat+length]['frame']
 root='artifacts/trailer-scene-cut' if take in ('train','camp') else 'artifacts/trailer-fort-cut' if take=='fort-merchant' else 'artifacts/trailer-sync-cut'
 shot={'name':name,'take':take,'frames':end-start,'crop_zoom':crop,'beat':beat,'source_root':root}
 if kind is None:
  shot.update(in_frame=int(time),scene='Fort Mercy surrounding scene; no fort establishing shot')
 else:
  file='events.csv' if isinstance(kind,int) else 'actions.csv';rows=list(csv.DictReader((ROOT/root/take/file).open()))
  event=min((r for r in rows if r['kind']==str(kind)),key=lambda r:abs(float(r['time'])-time));time=float(event['time'])
  target=bybeat[beat+offset];frame=math.floor(time*30+1e-4);source_in=frame-(target['frame']-start)
  assert source_in>=0
  shot['in_frame']=source_in
  anchor={'name':name,'take':take,'kind':kind,'source_event_seconds':time,'source_event_frame':frame,'source_in_frame':source_in,'cut_frame':start,'target_beat':beat+offset,'musical_accent_seconds':target['time'],'visible_action_seconds':target['frame']/30,'visual_error_ms':(target['frame']/30-target['time'])*1000}
  shot['action_anchor']=anchor;anchors.append(anchor)
  if isinstance(kind,int):
   nudge=target['time']-(start/30+time-source_in/30);assert abs(nudge)<.05
   shot['focus_event']={'kind':kind,'source_time':time,'nudge_seconds':nudge}
 shots.append(shot);beat+=length
assert beat==60
card=config['shots'][-1];card.update(name='ROUGHSHOD',frames=900-bybeat[60]['frame'],beat=60);shots.append(card)
config.update(title='Roughshod — faster scene cut /30seconds',output='trailer/scene-cut/roughshod-30s-scenes.mp4',shots=shots)
assert sum(s['frames'] for s in shots)==900
(HERE/'edit.json').write_text(json.dumps(config,indent=2)+'\n')
(HERE/'pacing.json').write_text(json.dumps({'seconds':30,'picture_shots':len(shots),'scene_shots':3,'live_shot_duration_min':min(s['frames']/30 for s in shots[:-1]),'live_shot_duration_max':max(s['frames']/30 for s in shots[:-1]),'action_anchors':len(anchors),'exact_sound_anchors':sum('focus_event' in s for s in shots),'cuts':[{'name':s['name'],'beat':s['beat'],'frame':bybeat[s['beat']]['frame']} for s in shots]},indent=2)+'\n')
print(f'{len(shots)}shots;{len(anchors)}action anchors;30seconds')
