#!/usr/bin/env python3
"""Capture a generated main-game encounter at real simulation speed, without HUD."""
import argparse, json, subprocess, time
from pathlib import Path
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser();p.add_argument('name');p.add_argument('--seed',type=int,default=2);p.add_argument('--room',type=int,default=1);p.add_argument('--mode',default='combat');p.add_argument('--seconds',type=float,default=8);p.add_argument('--fps',type=int,default=30);p.add_argument('--width',type=int,default=1920);p.add_argument('--height',type=int,default=1080);p.add_argument('--warmup',type=int,default=0);p.add_argument('--zoom',type=int,default=165);p.add_argument('--stage',default='');p.add_argument('--yaw',type=float,default=0)
p.add_argument('--vegetation',type=int,default=350);p.add_argument('--storm',type=float,default=0);p.add_argument('--storm-start',type=float,default=0);p.add_argument('--storm-end',type=float,default=1000)
a=p.parse_args();out=ROOT/'artifacts/trailer-vegetation-350'/a.name;out.mkdir(parents=True,exist_ok=True)
ffmpeg=imageio_ffmpeg.get_ffmpeg_exe();frames=round(a.seconds*a.fps)
cmd=['/tmp/roughshod-weather-trailer/capture','--mode',a.mode,'--seed',str(a.seed),'--room',str(a.room),'--out',str(out),'--frames',str(frames),'--fps',str(a.fps),'--width',str(a.width),'--height',str(a.height),'--warmup',str(a.warmup),'--zoom',str(a.zoom)]
cmd+=['--vegetation',str(a.vegetation),'--storm',str(a.storm),'--storm-start',str(a.storm_start),'--storm-end',str(a.storm_end)]
if a.stage:
 stage=json.loads((ROOT/'trailer/weather-cut/rooms.json').read_text())['rooms'][a.stage]
 assert a.seed==stage['seed'] and a.room==stage['room'],'Use the stage seed and room'
 stagefile=out/'room.txt';stagefile.write_text('player '+' '.join(map(str,stage['player']))+'\n'+''.join('prop '+' '.join(map(str,p))+'\n' for p in stage['props'])+''.join('enemy '+' '.join(map(str,e))+'\n' for e in stage['actors']))
 cmd += ['--stage',str(stagefile),'--yaw',str(a.yaw)]
start=time.monotonic()
with (out/'encode.log').open('w') as enc_log,(out/'capture.log').open('w') as log:
 encoder=subprocess.Popen([ffmpeg,'-y','-v','warning','-f','rawvideo','-pix_fmt','rgba','-s',f'{a.width}x{a.height}','-r',str(a.fps),'-i','pipe:0','-an','-c:v','libx264','-threads','4','-crf','18','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart',str(out/'video.mp4')],stdin=subprocess.PIPE,stderr=enc_log)
 try:
  result=subprocess.run([*cmd,'--video-fd',str(encoder.stdin.fileno())],cwd=ROOT,pass_fds=(encoder.stdin.fileno(),),stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
 finally:encoder.stdin.close()
 code=encoder.wait();elapsed=time.monotonic()-start
 (out/'capture.json').write_text(json.dumps({'arguments':vars(a),'command':cmd,'capture_returncode':result.returncode,'encoder_returncode':code,'elapsed_seconds':elapsed},indent=2)+'\n')
 if result.returncode or code:raise SystemExit(f'Capture failed; see {out}')
print(f'{out}: {elapsed:.1f}s wall time',flush=True)
for line in (out/'capture.log').read_text().splitlines():
 if line.startswith(('CAPTURE','FAIL','TAKE','CLEAN_CAPTURE')):print(line)
