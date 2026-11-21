from pathlib import Path
import subprocess,time,json,hashlib
root=Path.cwd(); report=root/'docs/reports/isaac-first-floor-parity/d14a25-latch-key'
cases=[('schema68',Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a24/campaign.save.balance/export.json')),('schema66',root/'docs/reports/isaac-first-floor-parity/d14a22-wire-coat-hanger/review-preset.json'),('schema69',report/'review-preset.json'),('custom69',report/'test-control-preset.json')]
results=[]
for name,preset in cases:
 log=Path('/tmp/deathward-d14a25')/(name+'.log')
 with log.open('w') as f:
  args=[str(root/'build/deathward'),'--expedition','--seed','741','--review-latch-key','--mute','--balance-preset',str(preset),'--save',str(Path('/tmp/deathward-d14a25')/(name+'-cli')/'campaign.save')]
  p=subprocess.Popen(args,stdout=f,stderr=subprocess.STDOUT,start_new_session=True)
  try:
   deadline=time.monotonic()+40
   while time.monotonic()<deadline and p.poll() is None:
    data=log.read_text()
    if 'LATCH_KEY_REVIEW room=1' in data:break
    time.sleep(.25)
   data=log.read_text(); assert 'LATCH_KEY_REVIEW room=1' in data and 'zoom=165' in data and 'god=0' in data,(name,data[-2000:])
   wanted='latch_available=0' if name=='custom69' else 'latch_available=1'
   assert wanted in data,(name,'Latch Key control missing')
   assert 'LATCH_KEY_REVIEW room=1 test_chests=1 keys=1' in data
   results.append({'case':name,'preset':str(preset),'sha256':hashlib.sha256(preset.read_bytes()).hexdigest(),'startup':'pass','zoom':165,'god':False,'room':1})
  finally:
   if p.poll() is None:p.terminate()
   try:p.wait(timeout=8)
   except subprocess.TimeoutExpired:p.kill();p.wait()
(report/'cli-loads.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS four fresh CLI loads:66/68/69/custom69,165% zoom, normal vulnerability')
