#!/usr/bin/env python3
"""Render an editable JSON cut from original-speed game footage and event-timed sound.

Dependencies: Python3, NumPy, SciPy, imageio-ffmpeg. Large intermediates stay in artifacts/.
"""
import argparse,csv,hashlib,json,math,re,subprocess,wave
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2]
HERE=Path(__file__).resolve().parent
WORK=ROOT/'artifacts/trailer-fort-scenes-v2/edit'
RATE=48000
# Names, variations, gain, cooldown copied from the accepted game's AudioSystem.cpp.
CLIPS=[('revolver',1,.8,.045),('stone',3,.38,.035),('flesh',3,.4,.035),('hurt',1,.85,.12),('dodge',1,.6,.1),('enemy_death',1,.5,.06),('player_death',1,.9,.4),('warning',1,.45,.09),('explosion',1,.65,.08),('pickup',1,.7,.08),('clear',1,.7,.2),('door',1,.45,.15),('ui',1,.55,.055),('test',1,.7,.25),('step_gravel',3,.5,.16),('step_wood',3,.45,.16),('step_mine',3,.5,.16),('revolver',1,.45,.07),('monster_attack',1,.45,.07)]

def wav_read(path):
 with wave.open(str(path)) as f:
  assert f.getsampwidth()==2,f'Expected signed PCM16: {path}'
  data=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(np.float64).reshape(-1,f.getnchannels())/32768
  sr=f.getframerate()
 if sr!=RATE:
  gcd=math.gcd(sr,RATE);data=resample_poly(data,RATE//gcd,sr//gcd,axis=0)
 return data

def wav_write(path,data):
 with wave.open(str(path),'wb') as f:
  f.setnchannels(data.shape[1]);f.setsampwidth(2);f.setframerate(RATE)
  f.writeframes(np.round(np.clip(data,-1,1)*32767).astype('<i2').tobytes())

def run(args,log):
 with log.open('w') as out:subprocess.run(args,stdout=out,stderr=subprocess.STDOUT,check=True,cwd=ROOT,start_new_session=True)

def audio(config):
 duration=sum(s['frames'] for s in config['shots'])/config['fps'];n=round(duration*RATE)
 effects=np.zeros((n,2));duck=np.ones(n);events=[];offset=0
 rng=np.random.default_rng(config['effects']['random_seed']);cache={}
 for shot in config['shots']:
  length=shot['frames']/config['fps']
  if 'take' in shot:
   begin=shot['in_frame']/config['fps'];end=begin+length;last={}
   path=ROOT/shot.get('source_root','artifacts/trailer-vegetation-350')/shot['take']/'events.csv'
   for r in csv.DictReader(path.open()):
    t=float(r['time']);kind=int(r['kind']);name,count,gain,cooldown=CLIPS[kind]
    if not begin<=t<end or t-last.get(kind,-1e9)<cooldown:continue
    last[kind]=t
    variant=int(rng.integers(count)) if count>1 else None
    file=ROOT/'assets/audio'/(name+(f'_{variant}' if variant is not None else '')+'.wav')
    if file not in cache:cache[file]=wav_read(file)[:,0]
    source=cache[file];pitch=1 if kind in (9,10,13) else rng.uniform(.98,1.02) if kind in (0,17) else rng.uniform(.94,1.06)
    samples=np.interp(np.arange(0,len(source),pitch),np.arange(len(source)),source)
    delta=np.array([float(r['x'])-float(r['listener_x']),float(r['z'])-float(r['listener_z'])]);distance=np.linalg.norm(delta)
    forward=np.array([float(r['target_x'])-float(r['camera_x']),float(r['target_z'])-float(r['camera_z'])]);forward/=max(1e-9,np.linalg.norm(forward))
    side=delta.dot(np.array([-forward[1],forward[0]]))/max(5,distance)
    pan=np.clip(.5-side*.42,.08,.92);spatial=max(0,1-distance/55)**1.5
    focus=shot.get('focus_event',{});is_focus=kind==focus.get('kind') and abs(t-focus.get('source_time',-999))<.0002
    emphasis=config['effects']['focus_gain'] if is_focus else config['effects']['background_gun_gain'] if kind in (0,17) else config['effects']['background_gain']
    samples*=gain*spatial*config['effects']['gain']*emphasis;stereo=np.column_stack((samples*np.sqrt(pan),samples*np.sqrt(1-pan)))
    nudge=focus.get('nudge_seconds',0) if is_focus else 0
    event_time=offset+t-begin+nudge;at=max(0,round(event_time*RATE));cap=min(n,round((offset+length+config['effects']['tail_seconds'])*RATE));stereo=stereo[:max(0,cap-at)]
    if not len(stereo):continue
    fade=min(round(.025*RATE),len(stereo));stereo[-fade:]*=np.linspace(1,0,fade)[:,None]
    effects[at:at+len(stereo)]+=stereo
    events.append({'take':shot['take'],'source_time':t,'timeline_time':event_time,'focus':is_focus,'sync_nudge_seconds':nudge,'kind':kind,'asset':str(file.relative_to(ROOT)),'pitch':float(pitch),'gain':float(gain*spatial*config['effects']['gain']*emphasis)})
    if kind in (0,8,17):
     amount=config['music']['duck_on_explosion' if kind==8 else 'duck_on_gunshot'];size=min(n-at,round((.5 if kind==8 else .2)*RATE))
     envelope=1-amount*np.exp(-np.arange(size)/(RATE*(.16 if kind==8 else .065)))
     duck[at:at+size]=np.minimum(duck[at:at+size],envelope)
  offset+=length
 music_config=config['music'];music=wav_read(ROOT/music_config['file']);start=round(music_config['in_seconds']*RATE);music=music[start:start+n].copy()
 assert len(music)==n,'Music source is shorter than the edit'
 gains=np.full(n,music_config['gain']);end_start=round((duration-config['shots'][-1]['frames']/config['fps'])*RATE)
 gains[end_start:]=np.linspace(music_config['gain'],music_config['end_card_gain'],n-end_start)
 music*=gains[:,None]*duck[:,None]
 fade_in=min(n,round(music_config['fade_in_seconds']*RATE));fade_out=min(n,round(music_config['fade_out_seconds']*RATE))
 music[:fade_in]*=np.linspace(0,1,fade_in)[:,None];music[-fade_out:]*=np.linspace(1,0,fade_out)[:,None]
 mix=music+effects;peak=float(np.max(np.abs(mix)));headroom=min(1,.94/max(peak,1e-9));mix*=headroom
 wav_write(WORK/'music.wav',music);wav_write(WORK/'effects.wav',effects);wav_write(WORK/'premix.wav',mix)
 (WORK/'sound-events.json').write_text(json.dumps(events,indent=2)+'\n')
 return {'events':len(events),'premix_peak_before_headroom':peak,'headroom_gain':headroom,'premix_peak':float(np.max(np.abs(mix))),'duration':duration}

def main():
 parser=argparse.ArgumentParser();parser.add_argument('--edit',type=Path,default=HERE/'edit.json');args=parser.parse_args()
 config=json.loads(args.edit.read_text());WORK.mkdir(parents=True,exist_ok=True);ffmpeg=imageio_ffmpeg.get_ffmpeg_exe();fps=config['fps'];width,height=config['resolution'];parts=[]
 for i,shot in enumerate(config['shots']):
  dest=WORK/f'{i:02d}.mp4';frames=shot['frames'];duration=frames/fps
  cmd=[ffmpeg,'-y','-v','warning']
  if 'take' in shot:
   source=ROOT/shot.get('source_root','artifacts/trailer-vegetation-350')/shot['take']/'video.mp4';cmd+=['-i',str(source)]
   vf=f"trim=start_frame={shot['in_frame']}:end_frame={shot['in_frame']+frames},setpts=PTS-STARTPTS,scale={width}:{height}:flags=lanczos,setsar=1"
   z=shot.get('crop_zoom',1)
   if z!=1:vf+=f",crop=iw/{z}:ih/{z},scale={width}:{height}:flags=lanczos"
  else:
   cmd+=['-loop','1','-framerate',str(fps),'-i',str(ROOT/shot['image'])]
   z=shot.get('zoom_end',1.0);fade=shot.get('fade_out_frames',0)
   vf=f"scale=3840:2160,zoompan=z='1+on*{z-1}/{max(1,frames-1)}':x='iw/2-iw/zoom/2':y='ih/2-ih/zoom/2':d=1:s={width}x{height}:fps={fps},setsar=1"
   if fade:vf+=f',fade=t=out:st={(frames-fade)/fps}:d={fade/fps}'
  cmd+=['-vf',vf,'-frames:v',str(frames),'-an','-r',str(fps),'-c:v','libx264','-threads','4','-preset','fast','-crf','18','-pix_fmt','yuv420p',str(dest)]
  run(cmd,WORK/f'{i:02d}-encode.log');parts.append(dest)
  print(f'Rendered {i+1}/{len(config["shots"])}: {shot["name"]}',flush=True)
 concat=WORK/'concat.txt';concat.write_text(''.join("file '"+str(x).replace("'","'\\''")+"'\n" for x in parts))
 run([ffmpeg,'-y','-v','warning','-f','concat','-safe','0','-i',str(concat),'-c','copy',str(WORK/'picture.mp4')],WORK/'concat.log')
 sound=audio(config);master=config['master'];norm=f"loudnorm=I={master['integrated_lufs']}:TP={master['true_peak_db']}:LRA={master['loudness_range']}"
 run([ffmpeg,'-hide_banner','-i',str(WORK/'premix.wav'),'-af',norm+':print_format=json','-f','null','-'],WORK/'loudness-analysis.log')
 analysis=json.loads(re.findall(r'\{[^{}]+\}',(WORK/'loudness-analysis.log').read_text())[-1]);sound['loudness_input']=analysis
 norm+=f":measured_I={analysis['input_i']}:measured_TP={analysis['input_tp']}:measured_LRA={analysis['input_lra']}:measured_thresh={analysis['input_thresh']}:offset={analysis['target_offset']}:linear=true"
 run([ffmpeg,'-y','-v','warning','-i',str(WORK/'premix.wav'),'-af',norm,'-ar',str(RATE),str(WORK/'master.wav')],WORK/'master.log')
 output=ROOT/config['output'];output.parent.mkdir(parents=True,exist_ok=True)
 run([ffmpeg,'-y','-v','warning','-i',str(WORK/'picture.mp4'),'-i',str(WORK/'master.wav'),'-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-b:a','320k','-ar',str(RATE),'-t',str(sound['duration']),'-movflags','+faststart',str(output)],WORK/'mux.log')
 sound['output']=str(output.relative_to(ROOT));sound['sha256']=hashlib.sha256(output.read_bytes()).hexdigest();sound['bytes']=output.stat().st_size
 (WORK/'render.json').write_text(json.dumps(sound,indent=2)+'\n');print(output,flush=True)
if __name__=='__main__':main()
