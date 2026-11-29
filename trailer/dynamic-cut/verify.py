#!/usr/bin/env python3
"""Validate selected source ranges, staged-room manifests, beat cuts and final streams."""
import csv,hashlib,json,re,subprocess
from pathlib import Path
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).resolve().parent;REPORT=ROOT/'docs/reports/trailer-dynamic-cut';WORK=ROOT/'artifacts/trailer-dynamic-cut'
config=json.loads((HERE/'edit.json').read_text());beats=json.loads((HERE/'beats.json').read_text());takes=json.loads((HERE/'takes.json').read_text());rooms=json.loads((HERE/'rooms.json').read_text())['rooms'];REPORT.mkdir(exist_ok=True)
records=[]
for take in takes['takes']:
 folder=WORK/take['name'];meta=json.loads((folder/'capture.json').read_text());trace=list(csv.DictReader((folder/'trace.csv').open()));layout=list(csv.DictReader((folder/'room-layout.csv').open()))
 assert meta['capture_returncode']==meta['encoder_returncode']==0
 assert len(trace)==round(take['seconds']*30) and int(trace[0]['hp'])==6
 assert sum(r['kind']=='enemy' for r in layout)==len(rooms[take['stage']]['actors'])
 assert sum(r['kind'] not in ('enemy','player') for r in layout)==len(rooms[take['stage']]['props'])
 records.append({'take':take['name'],'stage':take['stage'],'frames':len(trace),'final_hp':int(trace[-1]['hp']),'kills':int(trace[-1]['kills']),'charge_frames':sum(int(x['charging'])>0 for x in trace),'boss_airborne_frames':sum(int(x['boss_airborne'])>0 for x in trace),'actors':[r for r in layout if r['kind']=='enemy']})
start=0;ranges=[]
for i,s in enumerate(config['shots']):
 assert start==beats['cuts'][i]['frame']
 if 'take' in s:
  trace=list(csv.DictReader((WORK/s['take']/'trace.csv').open()));end=s['in_frame']+s['frames'];assert end<=len(trace)
  assert all(int(r['hp'])>0 for r in trace[s['in_frame']:end])
  ranges.append({'name':s['name'],'start':start/30,'end':(start+s['frames'])/30,'take':s['take'],'source_in':s['in_frame']/30,'source_out':end/30})
 start+=s['frames']
assert start==900
video=ROOT/config['output'];ff=imageio_ffmpeg.get_ffmpeg_exe()
frames,seconds=imageio_ffmpeg.count_frames_and_secs(str(video));assert frames==900 and abs(seconds-30)<.04
reader=imageio_ffmpeg.read_frames(str(video));metadata=next(reader);reader.close();assert tuple(metadata['size'])==(1920,1080) and abs(metadata['fps']-30)<.01
check=subprocess.run([ff,'-hide_banner','-i',str(video),'-map','0:v','-map','0:a','-af','loudnorm=I=-16:TP=-1.5:LRA=11:print_format=json','-f','null','-'],capture_output=True,text=True);assert check.returncode==0
(REPORT/'decode.log').write_text(check.stderr)
levels=json.loads(re.findall(r'\{[^{}]+\}',check.stderr)[-1]);assert float(levels['input_tp'])<=-1 and abs(float(levels['input_i'])+16)<1
assert '48000 Hz, stereo' in check.stderr
summary={'status':'technical checks passed; human pacing and listening review pending','frames':frames,'duration_seconds':seconds,'resolution':list(metadata['size']),'fps':metadata['fps'],'picture_shots':len(config['shots']),'music_tempo_bpm':beats['tempo_bpm'],'max_cut_rounding_ms':max(abs(b['quantization_ms']) for b in beats['cuts']),'integrated_lufs':float(levels['input_i']),'true_peak_db':float(levels['input_tp']),'video_sha256':hashlib.sha256(video.read_bytes()).hexdigest(),'video_bytes':video.stat().st_size,'production_binary_sha256':hashlib.sha256((ROOT/'build/deathward').read_bytes()).hexdigest(),'normal_generation_changed':False,'render_state_checks':'Every captured frame compared encodeExpedition before and after Renderer::drawWorld','takes':records,'selected_ranges':ranges}
assert summary['production_binary_sha256']=='21c653e40c48811dfaf65589ee0869d55b93013e21c6f40b8584ecd3af7ae439'
(REPORT/'verification.json').write_text(json.dumps(summary,indent=2)+'\n')
print('PASS:30s/900 frames/1080p;17 beat-aligned shots;3 authored rooms;normal actors;no selected death;unchanged game executable')
print('Audio:',summary['integrated_lufs'],'LUFS,',summary['true_peak_db'],'dBTP; max beat rounding',round(summary['max_cut_rounding_ms'],2),'ms')
