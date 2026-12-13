import sys,os,time,subprocess,json
from pathlib import Path
sys.path.insert(0,'/home/kambo/workspace/DeathWard/docs/reports/short-development/overrides')
import x11_window_check as x
out=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/tuning-t05');out.mkdir(exist_ok=True)
def hold(name):x.key(name,1);x.X.XFlush(x.d);time.sleep(.8);x.key(name,0);x.X.XFlush(x.d);time.sleep(1)
def slowclick(w,a,b):
 x.focus(w);ox,oy,_,_=x.geometry(w);x.T.XTestFakeMotionEvent(x.d,-1,ox+a,oy+b,0);x.T.XTestFakeButtonEvent(x.d,1,1,0);x.X.XFlush(x.d);time.sleep(.8);x.T.XTestFakeButtonEvent(x.d,1,0,0);x.X.XFlush(x.d);time.sleep(1)
def field(w,a,b,value):x.click(w,a,b);x.press('a','Control_L');x.press('BackSpace');x.text(value);time.sleep(.4)
if sys.argv[1]=='open':
 p=subprocess.Popen(['build/deathward','--short-dev','--mute','--gds-data-dir',str(out/'linux-final-ui-sessions'),'--overrides','/mnt/c/Users/bohus/AppData/Local/Roughshod/tuning-t04/windows-restored-original.json'],stdout=open(out/'linux-ui.log','w'),stderr=subprocess.STDOUT,start_new_session=True)
 (out/'linux-ui-pid.txt').write_text(str(p.pid))
 for _ in range(60):
  w=x.find('Short development',p.pid)
  if w:break
  time.sleep(1)
 assert w
 x.X.XResizeWindow(x.d,w,960,600);x.X.XFlush(x.d);time.sleep(18);x.focus(w);hold('Return');hold('Escape');slowclick(w,694,251);time.sleep(2)
 e=x.find('Roughshod Game Tuning',p.pid);assert e,x.windows();x.capture(e,out/'linux-initial.png');print('OPEN',p.pid,x.geometry(e))
