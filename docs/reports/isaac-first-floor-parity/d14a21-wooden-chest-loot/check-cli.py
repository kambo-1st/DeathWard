from pathlib import Path
import subprocess,time,json,hashlib
root=Path.cwd(); report=root/'docs/reports/isaac-first-floor-parity/d14a21-wooden-chest-loot'
cases=[('schema63',Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a19/campaign.save.balance/export.json')),('schema64',root/'docs/reports/isaac-first-floor-parity/d14a20-golden-chests/review-preset.json'),('schema65',report/'review-preset.json'),('custom65',report/'test-control-preset.json')]
results=[]
for name,preset in cases:
 log=Path('/tmp/deathward-d14a21')/(name+'.log')
 with log.open('w') as f:
  args=[str(root/'build/deathward'),'--expedition','--seed','741','--review-wooden-chests','--mute','--balance-preset',str(preset),'--save',str(Path('/tmp/deathward-d14a21')/(name+'-cli')/'campaign.save')]
  p=subprocess.Popen(args,stdout=f,stderr=subprocess.STDOUT,start_new_session=True)
  try:
   deadline=time.monotonic()+40
   while time.monotonic()<deadline and p.poll() is None:
    data=log.read_text()
    if 'WOODEN_CHEST_REVIEW room=1' in data:break
    time.sleep(.25)
   data=log.read_text(); assert 'WOODEN_CHEST_REVIEW room=1' in data and 'zoom=165' in data and 'god=0' in data,(name,data[-2000:])
   wanted='wooden_chest_source=0' if name=='custom65' else 'wooden_chest_source=1'
   assert wanted in data,(name,'wooden chest control missing')
   assert 'WOODEN_CHEST_REVIEW room=1 test_chests=5 test_keys=2' in data
   results.append({'case':name,'preset':str(preset),'sha256':hashlib.sha256(preset.read_bytes()).hexdigest(),'startup':'pass','zoom':165,'god':False,'room':1})
  finally:
   if p.poll() is None:p.terminate()
   try:p.wait(timeout=8)
   except subprocess.TimeoutExpired:p.kill();p.wait()
(report/'cli-loads.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS four fresh CLI loads:63/64/65/custom65,165% zoom, normal vulnerability')
