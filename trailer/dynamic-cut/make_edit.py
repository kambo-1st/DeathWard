#!/usr/bin/env python3
"""Author the short action montage on the measured beat boundaries."""
import json
from pathlib import Path
HERE=Path(__file__).resolve().parent
beats=json.loads((HERE/'beats.json').read_text());points=[b['frame'] for b in beats['cuts']]+[900]
# Source frames identify real actions; no speed changes or fabricated impacts.
choices=[
 ('Chain reaction','demolition',68,1.00),
 ('Buffalo rush / dodge','stampede',36,1.00),
 ('Gunmen and mounted guns','crossfire',0,1.00),
 ('Boar jump','boar',66,1.00),
 ('Light the fuse and roll','demolition',36,1.10),
 ('Take the upgrade','treasure',24,1.12),
 ('Crossfire dodge','crossfire',60,1.10),
 ('Second buffalo rush','stampede',132,1.00),
 ('Boar volley','boar',171,1.00),
 ('Surrounded','crossfire',153,1.00),
 ('Escape the boar','boar',300,1.00),
 ('After the blast','demolition',153,1.05),
 ('Incoming bullets','boar',456,1.00),
 ('Close buffalo pass','stampede',213,1.08),
 ('Keep moving','crossfire',240,1.08),
 ('Boss pressure','boar',390,1.00),
]
assert len(choices)+1==len(points)-1
shots=[]
for i,(name,take,start,zoom) in enumerate(choices):
 shots.append({'name':name,'take':take,'in_frame':start,'frames':points[i+1]-points[i],'crop_zoom':zoom,'beat':beats['cuts'][i]['beat']})
shots.append({'name':'ROUGHSHOD','image':'docs/artifacts/roughshod-steam-banner-2026-11-19/roughshod-banner.png','frames':900-points[-2],'zoom_end':1.035,'fade_out_frames':8,'beat':beats['cuts'][-1]['beat']})
config={'title':'Roughshod — dynamic trailer cut with authored rooms','fps':30,'resolution':[1920,1080],'output':'trailer/dynamic-cut/roughshod-dynamic-cut.mp4','music':{'file':'trailer/southern-grit_short-03.wav','in_seconds':beats['music_in_seconds'],'gain':.42,'end_card_gain':.46,'fade_in_seconds':.008,'fade_out_seconds':1.1,'duck_on_gunshot':.10,'duck_on_explosion':.20},'effects':{'gain':.85,'random_seed':291126,'tail_seconds':.12},'master':{'integrated_lufs':-16,'true_peak_db':-1.5,'loudness_range':11},'shots':shots}
(HERE/'edit.json').write_text(json.dumps(config,indent=2)+'\n')
print('EDIT:',len(shots),'shots,',sum(s['frames'] for s in shots),'frames')
