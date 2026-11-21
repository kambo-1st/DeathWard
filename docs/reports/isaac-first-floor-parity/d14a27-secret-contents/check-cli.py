from pathlib import Path
import subprocess,time,json,hashlib
root=Path.cwd();report=root/'docs/reports/isaac-first-floor-parity/d14a27-secret-contents';scratch=Path('/tmp/deathward-d14a27')
cases=[('schema69',Path('/home/kambo/.local/share/deathward/reviews/first-floor-d14a26/campaign.save.balance/export.json'),True),('schema66',root/'docs/reports/isaac-first-floor-parity/d14a22-wire-coat-hanger/review-preset.json',True),('schema70',report/'review-preset.json',True),('off70',report/'test-off-preset.json',False)]
results=[]
for name,preset,enabled in cases:
 log=scratch/(name+'-cli.log')
 with log.open('w') as f:
  args=[str(root/'build/deathward'),'--expedition','--seed','4','--mute','--balance-preset',str(preset),'--save',str(scratch/(name+'-cli')/'campaign.save')]
  args+=['--review-secret-room'] if enabled else ['--review-room','1']
  p=subprocess.Popen(args,stdout=f,stderr=subprocess.STDOUT,start_new_session=True)
  try:
   marker='SECRET_ACCESS_REVIEW room=4 secret=2' if enabled else 'ROOM_REVIEW room=1'
   deadline=time.monotonic()+40
   while time.monotonic()<deadline and p.poll() is None:
    if marker in log.read_text():break
    time.sleep(.25)
   data=log.read_text();assert marker in data and 'zoom=165' in data and 'hp=6 god=0' in data,(name,data[-2000:])
   assert 'secret_access='+str(int(enabled)) in data
   results.append(dict(case=name,preset=str(preset),sha256=hashlib.sha256(preset.read_bytes()).hexdigest(),startup='pass',zoom=165,normal_health=True,secret_access=enabled))
  finally:
   if p.poll() is None:p.terminate()
   try:p.wait(timeout=8)
   except subprocess.TimeoutExpired:p.kill();p.wait()
(report/'cli-loads.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS four fresh CLI loads:66/69/70/OFF70,165% zoom and normal health')
