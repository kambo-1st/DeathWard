#!/usr/bin/env python3
"""Execute bounded native contact and completion/reentry gates with supplied state."""
import csv, hashlib, importlib.util, struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
s=importlib.util.spec_from_file_location('a',Path(__file__).with_name('analyze-room-awards.py'));a=importlib.util.module_from_spec(s);s.loader.exec_module(a)
raw=a.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==a.M.SHA
pe=pefile.PE(data=raw);f=a.NativeAwards(pe,raw);n=f.n;u=f.u;grid=f.HEAP+0x10000;anim=grid+0x1000;desc=grid+0x2000;actors=grid+0x3000
f.write(f.ROOM+0xc,15);f.write(f.ROOM+4,desc);f.write(grid+0x24,16);f.write(grid+8,1);f.write(actors,n.PLAYER)
f.write(n.ebp-0x20,actors);f.write(n.ebp-0x18,1)
stop=0;calls=0

def hook(uc,pc,size,data):
 global stop,calls
 if pc in (0x8db5cf,0x8db5c0,0x8db7dc):stop=pc;uc.emu_stop();return
 sp=uc.reg_read(UC_X86_REG_ESP);ret=f.integer(sp)
 if pc==0x8dc6e0:calls+=1;cleanup=0
 elif pc==0x405740:cleanup=8;uc.reg_write(UC_X86_REG_EAX,0)
 else:raise RuntimeError(hex(pc))
 uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup);uc.reg_write(UC_X86_REG_EIP,ret)
for pc in (0x8db5cf,0x8db5c0,0x8db7dc,0x8dc6e0,0x405740):u.hook_add(UC_HOOK_CODE,hook,begin=pc,end=pc)
rows=[]
for state in (0,3,4):
 for dx in (0,29.99,30,30.01):
  for excluded in (False,True):
   f.write(grid+0xc,state);u.mem_write(n.PLAYER+0x1f88,bytes([excluded]));n.write_float(n.PLAYER+0x294,80+dx);n.write_float(n.PLAYER+0x298,160)
   u.reg_write(UC_X86_REG_EBP,n.ebp);u.reg_write(UC_X86_REG_EDI,grid);u.reg_write(UC_X86_REG_EBX,0);u.reg_write(UC_X86_REG_ESP,n.STACK+0xd000)
   u.reg_write(UC_X86_REG_XMM3,struct.unpack('<I',pe.get_data(0xb6acc4-0x400000,4))[0]);u.reg_write(UC_X86_REG_XMM5,struct.unpack('<I',pe.get_data(0xb6ab20-0x400000,4))[0])
   u.emu_start(0x8db4e0,n.STOP,count=1000);accepted=stop==0x8db5cf
   assert accepted==(state==0 and dx<30 and not excluded),(state,dx,excluded,accepted)
   rows.append(('contact',state,dx,int(excluded),int(accepted)))
# Animation pointer names a supplied nonlooping Switched state; no animation
# playback is substituted as verified native scheduling.
u.mem_write(anim,b'Switched\0');f.write(anim+0x14,15);u.mem_write(anim+0x34,b'\0');f.write(grid+0x74,anim)
for state in (0,3,4):
 for playing in (0,1):
  for elapsed in (3,4,5):
   for cleared in (0,1):
    f.write(grid+0xc,state);u.mem_write(grid+0x84,bytes([playing]));u.mem_write(f.ROOM,b'\x01');f.write(f.GAME+0x1a30dc,100+elapsed);f.write(f.ROOM+0x11f0,100);f.write(desc+0x44,cleared)
    u.reg_write(UC_X86_REG_EDI,grid);u.reg_write(UC_X86_REG_ESP,n.STACK+0xd000);calls=0;u.emu_start(0x8db6d8,n.STOP,count=1000)
    expected_call=int((state==0 and not playing) or (state==4 and elapsed==4))
    expected_state=3 if (state==0 and not playing) or (state==4 and elapsed>4 and cleared) else state
    assert calls==expected_call and f.integer(grid+0xc)==expected_state
    rows.append(('completion',state,playing,elapsed,cleared,f.integer(grid+0xc),calls))
out=a.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/source/gates.csv'
with out.open('w') as stream:
 w=csv.writer(stream,lineterminator='\n');w.writerow(['case','state','contact_dx_or_playing','excluded_or_elapsed','accepted_or_cleared','state_after','event_calls']);w.writerows(rows)
print('PASS24 native contact /36 completion-reentry supplied-state cases')
