#!/usr/bin/env python3
"""Pinned first/second sacrifice reward kernel; world and player damage are bounded endpoints."""
import argparse,csv,hashlib,importlib.util,io,json,struct
from pathlib import Path
import capstone,pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
spec=importlib.util.spec_from_file_location('awards',Path(__file__).with_name('analyze-room-awards.py'));A=importlib.util.module_from_spec(spec);spec.loader.exec_module(A)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;b=n.ebp;grid=f.HEAP+0x10000
 out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a32-sacrifice-spikes/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 def table(name,cols,rows):
  s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(cols);w.writerows(rows);save(name,s.getvalue().encode())
 spawned=[];reached=[]
 def host(uc,at,size,data):
  if at in [0x6db75b,0x6dbcc5,0x6edcf2,0x6db259,0x6db369,0x6dbccb]:reached.append(at);uc.emu_stop();return
  sp=uc.reg_read(UC_X86_REG_ESP);ret=f.integer(sp)
  if at==0x7cf240:result=f.integer(sp+4);uc.mem_write(result,struct.pack('<2f',0,0));cleanup=20
  elif at==0x422e20:spawned.append(struct.unpack('<7I',uc.mem_read(sp+4,28)));result=grid+0x1000;cleanup=28
  else:raise RuntimeError(hex(at))
  uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup);uc.reg_write(UC_X86_REG_EIP,ret)
 for at in [0x7cf240,0x422e20,0x6db75b,0x6dbcc5,0x6edcf2,0x6db259,0x6db369,0x6dbccb]:u.hook_add(UC_HOOK_CODE,host,begin=at,end=at)
 rows=[]
 for before in [0,1]:
  for seed in [((i+1)*0x9e3779b9)&0xffffffff for i in range(2048)]+[1,6,20,42,12345,0xffffffff]:
   spawned.clear();reached.clear();u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000);u.reg_write(UC_X86_REG_EBX,grid)
   f.write(grid+8,0);f.write(grid+0x18,before);u.mem_write(grid+0x2c,struct.pack('<4I',seed,5,9,7));f.write(f.GAME+0x1822c,0)
   u.emu_start(0x6db397,0x6dbcc5,count=10000)
   assert len(spawned)<=1 and all(v[0]==5 and v[1]==20 and v[5]==1 for v in spawned)
   rows.append([seed,before,f.integer(grid+0x18),f.integer(grid+0x2c),int(bool(spawned)),spawned[0][6] if spawned else 0,f.integer(b-0x20)])
 table('native-early-rewards.csv',['seed','before','after_count','after_grid_seed','penny','pickup_seed','local_after'],rows)
 # Run original reward admission predicates after a supplied successful damage result.
 gates=[];room=f.HEAP+0x20000;descriptor=f.HEAP+0x30000;player=n.PLAYER
 f.write(f.GAME+0x18190,room);f.write(room+4,descriptor)
 for gridtype in [8,9]:
  for entitytype in [1,2,3]:
   for roomtype in [1,13]:
    for disabled in [0,4]:
     reached.clear();f.write(grid+4,gridtype);f.write(grid+8,0);f.write(player+0x28,entitytype);f.write(player+0x2c,0);f.write(room+8,roomtype);f.write(descriptor+0x44,disabled)
     u.reg_write(UC_X86_REG_EBX,grid);u.reg_write(UC_X86_REG_ESI,player);u.reg_write(UC_X86_REG_EDI,128);u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000)
     u.emu_start(0x6db30f,0x6dbccb,count=1000)
     gates.append([gridtype,entitytype,roomtype,disabled,int(0x6db369 in reached)])
 table('native-reward-gates.csv',['grid_type','entity_type','room_type','descriptor_flags','accepted'],gates)
 md=capstone.Cs(3,4);windows=[]
 for name,start,end in [('spike-damage',0x6edca0,0x6edd0a),('damage-admission',0x6db231,0x6db261),('reward-gates-counter',0x6db30f,0x6db3c4),('early-rewards',0x6db659,0x6db76a),('later-dependencies',0x6db76a,0x6db93c),('grid-rng-constructor',0x6dad90,0x6dadf4)]:
  blob=pe.get_data(start-0x400000,end-start);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,start))+'\n').encode());windows.append(dict(name=name,start=hex(start),end=hex(end),sha256=hashlib.sha256(blob).hexdigest()))
 manifest=dict(executable_sha256=A.M.SHA,reward_cases=len(rows),gate_cases=len(gates),windows=windows,grid_rng_shifts=[5,9,7],reward_rng_shifts=[1,5,19],source_damage_half_hearts=2,source_damage_flags='0x10000080',source_grid_radius=11,scope='First two sacrifices only, ordinary supplied profile (special bomb achievement flag absent). Source original grid RNG shifts and supplied nonzero grid state; grid seed initialization wrapper remains unverified. Damage gate branch disassembly preserved; full TakeDamage, contact/scheduler, knockback, flying/items and source factory/placement not claimed. Later offerings not enabled.',full_native_acceptance=False)
 save('manifest.json',(json.dumps(manifest,indent=2)+'\n').encode());print('PASS',len(rows),'native early rewards,',len(gates),'reward gates')
if __name__=='__main__':main()
