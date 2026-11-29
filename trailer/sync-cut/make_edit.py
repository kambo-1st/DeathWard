#!/usr/bin/env python3
"""Place an actual visible action on a musical accent within each shot."""
import csv,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).resolve().parent
old=json.loads((ROOT/'trailer/dynamic-cut/edit.json').read_text());config=json.loads(json.dumps(old));accents=json.loads((HERE/'music-accents.json').read_text())['accents']
# name, take, event kind (or a recorded state transition), desired source moment, musical beat inside shot.
anchors=[
 ('Chain reaction','demolition',8,2.26667,0),
 ('Dodge the charge','stampede',4,1.35,1),
 ('Revolver on the beat','crossfire',0,1.56667,1),
 ('Boar landing','boar','boss_landing',3.6,1),
 ('Fuse and dodge','demolition',4,1.75,1),
 ('Collect the upgrade','treasure',9,1.01667,1),
 ('Explosive crossfire','crossfire',8,4.55,2),
 ('Second buffalo dodge','stampede',4,4.78333,1),
 ('Fire at the boar','boar',0,7.26667,1),
 ('Escape the gunmen','crossfire',4,6.85,1),
 ('Boss touches down','boar','boss_landing',12.3,1),
 ('Dodge through the aftermath','demolition',4,5.4,1),
 ('Boar lands beside the player','boar','boss_landing',15.9,1),
 ('Close-range hit','stampede',5,7.96667,0),
 ('Last gunfight dodge','crossfire',4,8.76667,2),
 ('Final shot','boar',0,9.86667,1),
]
report=[];cut=0
for i,(name,take,kind,near,inside) in enumerate(anchors):
 shot=config['shots'][i];source=ROOT/'artifacts/trailer-sync-cut'/take
 file='events.csv' if isinstance(kind,int) else 'actions.csv'
 records=list(csv.DictReader((source/file).open()));candidates=[r for r in records if r['kind']==str(kind)]
 assert candidates,(take,kind)
 event=min(candidates,key=lambda r:abs(float(r['time'])-near));at=float(event['time']);assert abs(at-near)<.5,(name,at,near)
 beat=shot['beat']+inside;target=accents[beat]['time'];frame=max(0,round(target*30));source_frame=math.floor(at*30+1e-3)
 begin=source_frame-(frame-cut);trace=list(csv.DictReader((source/'trace.csv').open()))
 assert begin>=0 and begin+shot['frames']<=len(trace),(name,begin,len(trace))
 assert all(int(r['hp'])>0 for r in trace[begin:begin+shot['frames']])
 visual_time=(cut+source_frame-begin)/30
 row={'shot':i+1,'name':name,'take':take,'kind':kind,'source_event_seconds':at,'source_event_frame':source_frame,'source_in_frame':begin,'cut_frame':cut,'target_beat':beat,'musical_accent_seconds':target,'visible_action_seconds':visual_time,'visual_error_ms':(visual_time-target)*1000}
 shot.update(name=name,take=take,in_frame=begin,action_anchor=row)
 shot.pop('focus_event',None)
 if isinstance(kind,int):
  original_sound=cut/30+at-begin/30;nudge=target-original_sound;assert abs(nudge)<.05
  shot['focus_event']={'kind':kind,'source_time':at,'nudge_seconds':nudge};row['sound_nudge_ms']=nudge*1000
 report.append(row);cut+=shot['frames']
config['title']='Roughshod — synchronized actions / clean footage'
config['output']='trailer/sync-cut/roughshod-synchronized.mp4'
config['music'].update(gain=.48,end_card_gain=.51,duck_on_gunshot=.035,duck_on_explosion=.08)
config['effects'].update(gain=.8,focus_gain=1.15,background_gain=.55,background_gun_gain=.36)
config['shots'][-1]['name']='ROUGHSHOD — musical accent'
(HERE/'edit.json').write_text(json.dumps(config,indent=2)+'\n')
(ROOT/'docs/reports/trailer-sync-cut/action-sync.json').write_text(json.dumps({'fps':30,'action_count':len(report),'playback_speed':1,'max_visual_error_ms':max(abs(r['visual_error_ms']) for r in report),'source_media_retimed':False,'actions':report},indent=2)+'\n')
print('Aligned',len(report),'visible actions; maximum rounding',round(max(abs(r['visual_error_ms']) for r in report),2),'ms')
for r in report:print(r['shot'],r['name'],'source',r['source_in_frame'],'accent',round(r['musical_accent_seconds'],3),'error',round(r['visual_error_ms'],1),'ms')
