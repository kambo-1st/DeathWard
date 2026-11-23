from pathlib import Path
import os,subprocess,sys
p=Path(__file__).resolve().parent
for scene,label,control in [('crowded','control-1',True),('crowded','detail-2',False),('entrance','detail-1',False),('crowded','detail-3',False),('crowded','control-2',True),('crowded','detail-4',False)]:
 env=os.environ.copy()
 if control:env['DW_PROFILE_CONTROL']='1'
 else:env.pop('DW_PROFILE_CONTROL',None)
 print('START',scene,label,flush=True)
 subprocess.run([sys.executable,str(p/'run_profile.py'),scene,label],env=env,check=True)
 print('DONE',scene,label,flush=True)
