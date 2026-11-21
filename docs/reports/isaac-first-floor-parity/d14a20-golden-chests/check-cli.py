from pathlib import Path
import subprocess,time,json,hashlib
root=Path.cwd(); report=root/'docs/reports/isaac-first-floor-parity/d14a20-golden-chests'
cases=[('schema62',Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a18/campaign.save.balance/export.json')),('schema63',Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a19/campaign.save.balance/export.json')),('schema64',report/'review-preset.json'),('custom64',report/'test-control-preset.json')]
results=[]
for name,preset in cases:
 log=Path('/tmp/deathward-d14a20')/(name+'.log')
 with log.open('w') as f:
  args=[str(root/'build/deathward'),'--expedition','--seed','741','--review-golden-chest','--mute','--balance-preset',str(preset),'--save',str(Path('/tmp/deathward-d14a20')/(name+'-cli')/'campaign.save')]
  p=subprocess.Popen(args,stdout=f,stderr=subprocess.STDOUT,start_new_session=True)
  try:
   deadline=time.monotonic()+40
   while time.monotonic()<deadline and p.poll() is None:
    data=log.read_text()
    if 'GOLDEN_CHEST_REVIEW room=6' in data:break
    time.sleep(.25)
   data=log.read_text(); assert 'GOLDEN_CHEST_REVIEW room=6' in data and 'zoom=165' in data and 'god=0' in data,(name,data[-2000:])
   wanted='golden_chests=0 golden_chest_cost=2' if name=='custom64' else 'golden_chests=1 golden_chest_cost=1'
   assert wanted in data,(name,'golden chest controls missing')
   assert 'GOLDEN_CHEST_REVIEW room=6 keys=0 gold=0 test_pickups=2 god=0' in data
   results.append({'case':name,'preset':str(preset),'sha256':hashlib.sha256(preset.read_bytes()).hexdigest(),'startup':'pass','zoom':165,'god':False,'room':6})
  finally:
   if p.poll() is None:p.terminate()
   try:p.wait(timeout=8)
   except subprocess.TimeoutExpired:p.kill();p.wait()
(report/'cli-loads.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS four fresh CLI loads:62/63/64/custom64,165% zoom, normal vulnerability')
