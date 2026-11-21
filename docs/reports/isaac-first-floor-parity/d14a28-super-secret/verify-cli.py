from pathlib import Path
import subprocess,time,json,hashlib
root=Path.cwd();report=root/'docs/reports/isaac-first-floor-parity/d14a28-super-secret';work=Path('/tmp/deathward-d14a28/cli');work.mkdir(parents=True,exist_ok=True)
old=Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a27/campaign.save.balance/export.json')
older=Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a25/campaign.save.balance/export.json')
current=report/'review-preset.json';off=report/'test-off-preset.json'
original=json.loads(old.read_text());new=json.loads(current.read_text());assert all(new['resolved'][k]==v for k,v in original['resolved'].items());assert new['resolved']['source_super_secret_rooms'] is True
records=[]
for name,preset,review,marker in [('schema69',older,'--review-super-secret-room','SUPER_SECRET_REVIEW'),('schema70',old,'--review-super-secret-room','SUPER_SECRET_REVIEW'),('schema71',current,'--review-super-secret-room','SUPER_SECRET_REVIEW'),('off71',off,'--review-secret-room','SECRET_ACCESS_REVIEW')]:
 command=[str(root/'build/deathward'),'--expedition','--seed','159',review,'--mute','--balance-preset',str(preset),'--save',str(work/name/'campaign.save')]
 log=work/(name+'.log')
 with log.open('w') as fp:
  proc=subprocess.Popen(command,stdout=fp,stderr=subprocess.STDOUT,start_new_session=True)
  try:
   deadline=time.monotonic()+90;startup=None
   while time.monotonic()<deadline:
    output=log.read_text(errors='replace')
    lines=[s for s in output.splitlines() if s.startswith(marker+' ')]
    if lines:startup=lines[-1];break
    if proc.poll() is not None:raise RuntimeError(f'{name} exited {proc.returncode}: {output[-1500:]}')
    time.sleep(.2)
   assert startup and 'hp=6' in startup and 'god=0' in startup and 'enabled=1' in startup,name
   assert 'zoom=165 ' in output and 'speed=1.1 ' in output,name
   records.append(dict(case=name,preset=str(preset),sha256=hashlib.sha256(preset.read_bytes()).hexdigest(),startup=startup,accepted_zoom=165,accepted_speed=1.1,passed=True));print('PASS',name,startup,flush=True)
  finally:
   if proc.poll() is None:proc.terminate()
   try:proc.wait(timeout=10)
   except subprocess.TimeoutExpired:proc.kill();proc.wait()
(report/'cli-validation.json').write_text(json.dumps(dict(cases=records,preserved_prior_fields=len(original['resolved']),original_preset_sha256=hashlib.sha256(old.read_bytes()).hexdigest(),new_preset_sha256=hashlib.sha256(current.read_bytes()).hexdigest()),indent=2)+'\n')
