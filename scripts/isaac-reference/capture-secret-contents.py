#!/usr/bin/env python3
"""Pin secret7.8.0 slots and execute native web admission / secret-room coin resolution.
Hosted web endpoint only observes the requested slow; it does not prove the whole status scheduler.
"""
from pathlib import Path
import importlib.util,argparse,hashlib,json,struct,csv,io
import pefile,capstone
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
def module(name,file):
 s=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file));m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
A=module('awards','analyze-room-awards.py');F=module('floor','audit-live-floor.py')
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a27-secret-contents/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  p=out/name
  if args.check:assert p.read_bytes()==data,name
  else:p.write_bytes(data)
 def table(name,fields,rows):
  b=io.StringIO();w=csv.writer(b,lineterminator='\n');w.writerow(fields);w.writerows(rows);save(name,b.getvalue().encode())
 rooms,stb=F.read_stb(F.SOURCE/'rooms/00.special rooms.stb');room=next(r for r in rooms if (r['type'],r['variant'],r['subtype'])==(7,8,0));assert len(room['slots'])==12
 save('room.json',(json.dumps(room,indent=2)+'\n').encode())
 raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA;pe=pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u
 f.write(f.ROOM+8,7);coins=[];slotrows=[]
 for seed in [985072297]+[((i+1)*0x9e3779b9)&0xffffffff for i in range(128)]:
  rng=n.STACK+0x1000;u.mem_write(rng,struct.pack('<4I',seed,2,7,7))
  for ordinal,slot in enumerate(room['slots']):
   sp=n.STACK+0x9000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,rng);f.run(0x7a7e20);state=f.integer(rng)
   choice=slot['choices'][0];assert len(slot['choices'])==1
   slotrows.append([seed,ordinal,state,slot['x'],slot['y'],choice['type'],choice['variant'],choice['subtype']])
   if choice['type']==5:
    v,st=f.pickup(state,20,False);coins.append([seed,ordinal,state,v,st])
 table('native-slots.csv',['spawn_seed','ordinal','seed','x','y','type','variant','subtype'],slotrows)
 table('native-coins.csv',['spawn_seed','ordinal','pickup_seed','variant','subtype'],coins)
 # Actual web Update, synthetic ordinary player and grid index. Observe the
 # AddSlowing request; no movement factor/status timer is replaced in this slice.
 web=f.HEAP+0x20000;player=n.PLAYER;f.write(f.ROOM+12,15);f.write(web+0x24,37)
 requested=[]
 def slow(u,a,size,data):
  sp=u.reg_read(UC_X86_REG_ESP);requested.append((f.integer(sp+8),struct.unpack('<f',u.mem_read(sp+12,4))[0]));ret=f.integer(sp);u.reg_write(UC_X86_REG_ESP,sp+60);u.reg_write(UC_X86_REG_EIP,ret)
 u.hook_add(UC_HOOK_CODE,slow,begin=0x685400,end=0x685400)
 webrows=[]
 for state in [0,1]:
  for frame in range(8):
   for collision in range(7):
    for dx,dz in [(0,0),(19.9,19.9),(20,0),(-20.1,0),(20.9,0),(21,0),(21.1,0),(0,30)]:
     requested.clear();f.write(web+12,state);f.write(f.GAME+0x1a30dc,frame);f.write(player+0x17c,collision)
     n.write_float(player+0x294,320+dx);n.write_float(player+0x298,200+dz)
     sp=n.STACK+0x9000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,web);f.run(0x6f03e0)
     assert len(requested)<=1
     ticks,factor=requested[0] if requested else (0,0);webrows.append([state,frame,collision,dx,dz,len(requested),ticks,factor])
 table('native-web.csv',['destroyed','frame','grid_collision','dx','dy','calls','ticks','factor'],webrows)
 motionrows=[];steady=[]
 for speed in [1,1.1,2]:
  for strength in [1,.75]:
   motion=A.M.NativeMotion(pe);p=motion.PLAYER;v=motion.u;b=motion.ebp
   for offset,value in [(0x2c0,1),(0x2c4,1),(0x2f4,1),(0x304,strength)]:motion.write_float(p+offset,value)
   v.mem_write(p+0x160,struct.pack('<I',128))
   for tick in range(240):
    v.reg_write(UC_X86_REG_EDI,p);v.reg_write(UC_X86_REG_ESP,b-0x100);v.reg_write(UC_X86_REG_EBP,b);motion.run(0x686406,0x686497)
    realized=motion.read_float(p+0x2b8);motion.step(1,0,speed);motion.run(0x750a4a,0x750a77)
    motionrows.append([speed,strength,tick,realized,motion.read_float(p+0x2b8),motion.read_float(p+0x2c4)])
   steady.append(dict(speed=speed,strength=strength,velocity=realized))
 table('native-player-web.csv',['speed','strength','tick','realized','outgoing','friction'],motionrows)
 save('player-steady.json',(json.dumps(steady,indent=2)+'\n').encode())
 md=capstone.Cs(3,4);windows=[]
 for name,a,z in [('player-web-friction',0x750a4a,0x750a77),('player-base',0x686406,0x686497),('web-update',0x6f03e0,0x6f0647),('web-destroy',0x6f0650,0x6f0699),('slow-request',0x685400,0x685508),('xml-grid-dispatch',0x7acd9b,0x7ace1f),('web-constructor',0x6dc1b9,0x6dc1e4)]:
  b=pe.get_data(a-0x400000,z-a);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(b,a))+'\n').encode());windows.append(dict(name=name,start=hex(a),end=hex(z),sha256=hashlib.sha256(b).hexdigest()))
 save('manifest.json',(json.dumps(dict(executable_sha256=A.M.SHA,stb=stb,slot_cases=len(slotrows),coin_cases=len(coins),web_cases=len(webrows),player_motion_cases=len(motionrows),windows=windows,scope='Original RNG and whole coin resolver with room type7, empty inventory and represented rare gates off. Original web Update with supplied frame, grid collision, grid index, player position and destroyed state; AddSlowing observed only. Player base/steering/slow friction execute in source order with supplied persistent Slow state, producing1440 native states. Native destroy routine preserved as static context. No whole status scheduler, NPC web response, fire/bomb caller, native geometry or full actor acceptance claimed.',full_native_acceptance=False),indent=2)+'\n').encode());print('PASS',len(slotrows),'slots',len(coins),'coins',len(webrows),'web admission cases')
if __name__=='__main__':main()
