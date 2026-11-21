"""Linux/X11 integration check on the isolated save copied by game-review.cpp.
Requires development-only python-xlib, never used by the game.
"""
from pathlib import Path
import subprocess,time
from Xlib import X,display,protocol
root=Path.cwd();save=Path('/tmp/deathward-resume/cli.save');before=save.read_bytes()
d=display.Display();pid_atom=d.intern_atom('_NET_WM_PID')
def window_for(pid):
 def visit(w):
  try:
   p=w.get_full_property(pid_atom,X.AnyPropertyType)
   if p is not None and len(p.value) and p.value[0]==pid:return w
   for child in w.query_tree().children:
    match=visit(child)
    if match:return match
  except Exception:pass
  return None
 return visit(d.screen().root)
def close(w):
 e=protocol.event.ClientMessage(window=w,client_type=d.intern_atom('WM_PROTOCOLS'),data=(32,[d.intern_atom('WM_DELETE_WINDOW'),X.CurrentTime,0,0,0]))
 w.send_event(e,event_mask=0);d.flush()
for failed_write in (False,True):
 with open('/tmp/deathward-resume/cli-runtime.log','a') as log:
  p=subprocess.Popen([str(root/'build/deathward'),'--expedition','--seed','999','--mute','--save',str(save)],stdout=log,stderr=subprocess.STDOUT)
  try:
   deadline=time.monotonic()+30;w=None
   while time.monotonic()<deadline and p.poll() is None:
    w=window_for(p.pid)
    if w:break
    time.sleep(.2)
   assert w and p.poll() is None,'game window failed to open'
   time.sleep(3);assert p.poll() is None,'game failed during startup'
   assert save.read_bytes()==before,'startup changed the saved expedition'
   temp=Path(str(save)+'.tmp')
   if failed_write:temp.mkdir()
   close(w)
   if failed_write:
    time.sleep(2);assert p.poll() is None,'failed save closed the application'
    assert save.read_bytes()==before,'failed save modified the previous checkpoint'
    temp.rmdir();close(w)
   assert p.wait(timeout=15)==0,'window close failed'
   assert save.read_bytes()==before,'paused close/reopen changed saved gameplay or tuning'
   print('PASS CLI --expedition --seed999 preserves existing seed/state; OS window close; forced_write_failure='+str(failed_write),flush=True)
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=10)
d.close()
