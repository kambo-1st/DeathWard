#!/usr/bin/env python3
"""Pinned ordinary coin-beggar damage gates and destruction requests; world endpoints hosted."""
import argparse,csv,hashlib,importlib.util,io,json,struct
from pathlib import Path
import capstone,pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
spec=importlib.util.spec_from_file_location('awards',Path(__file__).with_name('analyze-room-awards.py'));A=importlib.util.module_from_spec(spec);spec.loader.exec_module(A)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;b=n.ebp;actor=f.HEAP+0x10000
 out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a31-beggar-explosions/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 def table(name,cols,rows):
  s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(cols);w.writerows(rows);save(name,s.getvalue().encode())
 stops={0x6400b8,0x640df4,0x63fae1,0x63fb3e,0x63fb8c,0x63fbda,0x63fffd,0x640053};spawned=[];reached=[]
 def host(uc,at,size,data):
  if at in stops:reached.append(at);uc.emu_stop();return
  sp=uc.reg_read(UC_X86_REG_ESP);ret=f.integer(sp);result=0;cleanup=0
  if at==0x6c3450:result=uc.reg_read(UC_X86_REG_ECX);uc.mem_write(result,struct.pack('<2f',0,0))
  elif at==0x422e20:spawned.append(struct.unpack('<7I',uc.mem_read(sp+4,28)));result=actor+0x1000;cleanup=28
  elif at==0x91d680:f.write(f.integer(sp+12),0);cleanup=12 # No represented trinket modifiers.
  elif at==0x43dcd0:cleanup=4
  else:raise RuntimeError(hex(at))
  uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup);uc.reg_write(UC_X86_REG_EIP,ret)
 for at in stops|{0x6c3450,0x422e20,0x91d680,0x43dcd0}:u.hook_add(UC_HOOK_CODE,host,begin=at,end=at)
 gates=[]
 for state in range(6):
  for flags in [0,4,32,36,0x1000004]:
   for damage in [0,1,100]:
    reached.clear();sp=n.STACK+0x7000;f.write(actor+0x2c,4);f.write(actor+0x360,state)
    u.mem_write(sp,struct.pack('<If4I',n.STOP,float(damage),flags,0,actor+0x2000,0));u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,actor)
    u.emu_start(0x640070,n.STOP,count=10000);assert reached and reached[-1] in [0x6400b8,0x640df4]
    gates.append([state,flags,damage,int(reached[-1]==0x640df4),f.integer(actor+0x360)])
 table('native-blast-gates.csv',['state','damage_flags','damage','accepted','after_state'],gates)
 floor=[]
 for flags in [0,1,2,3,4,8,255,0x80000000]:
  f.write(actor+0x2c,4);f.write(f.GAME+0x1822c,flags);u.reg_write(UC_X86_REG_EBX,actor);u.emu_start(0x640e86,0x640eda,count=100)
  after=f.integer(f.GAME+0x1822c);assert after==flags|1;floor.append([flags,after])
 table('native-floor-flag.csv',['before','after'],floor)
 rows=[]
 for seed in [((i+1)*0x9e3779b9)&0xffffffff for i in range(4096)]+[1,6,20,42,12345,0xffffffff]:
  spawned.clear();reached.clear();u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000);u.reg_write(UC_X86_REG_EBX,actor)
  f.write(b-0x48,0);f.write(b-0x4c,actor);f.write(actor+0x344,seed);u.mem_write(actor+0x334,struct.pack('<4I',seed,1,11,6))
  u.emu_start(0x63fa5d,0x640064,count=100000);assert reached and 1<=len(spawned)<=9
  assert all(v[0]==5 and v[1] in [10,20,30,40,50,60,70,350] and v[5]==0 for v in spawned)
  pairs=[v for row in spawned for v in (row[1],row[6])]+[0]*(18-2*len(spawned))
  rows.append([seed,len(spawned),*pairs,f.integer(actor+0x334)])
 table('native-blast-drops.csv',['seed','count',*[n for i in range(9) for n in (f'variant{i}',f'seed{i}')],'after_seed'],rows)
 md=capstone.Cs(3,4);windows=[]
 for name,start,end in [('damage-gate',0x640070,0x6400d9),('damage-state',0x64087e,0x640916),('removal-floor-flag',0x640df4,0x640f0b),('destroy-setup',0x63f660,0x63f6c3),('beggar-drops',0x63fa5d,0x64000e)]:
  blob=pe.get_data(start-0x400000,end-start);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,start))+'\n').encode());windows.append(dict(name=name,start=hex(start),end=hex(end),sha256=hashlib.sha256(blob).hexdigest()))
 manifest=dict(executable_sha256=A.M.SHA,gate_cases=len(gates),drop_cases=len(rows),floor_flag_cases=len(floor),windows=windows,rng_shifts=[1,11,6],scope='Original6.4 explosion/state gates, destruction category/count/seed ordering and floor flag bit0. Supplied accepted donation RNG shift triplet1/11/6; initial source actor RNG wrapper remains unverified. Daemons Tail and other trinket modifiers absent. Cosmetic throwing placement and factory hosted. Full source actor/factory/physics/profile/eligibility/scheduler equivalence not claimed.',full_native_acceptance=False)
 save('manifest.json',(json.dumps(manifest,indent=2)+'\n').encode());print('PASS',len(gates),'native gates,',len(rows),'native destruction outcomes,',len(floor),'floor flags')
if __name__=='__main__':main()
