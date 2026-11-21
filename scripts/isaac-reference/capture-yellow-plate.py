#!/usr/bin/env python3
"""Original yellow-plate choice kernels, supplied ordinary Basement I/profile/geometry."""
import argparse,csv,hashlib,importlib.util,io,json,struct
from pathlib import Path
import pefile,capstone
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
def module(name,file):
 spec=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
A=module('awards','analyze-room-awards.py')
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args();raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;grid=f.HEAP+0x10000;out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 f.write(f.GAME,1);f.write(f.GAME+4,0);f.write(f.GAME+0x243624,0);f.write(f.ROOM+0xc,15);f.write(f.ROOM+0x1e84,1);f.write(grid+8,1);f.write(grid+0x24,16)
 outputs=[];enemy=None;eligible=True
 def host(uc,pc,size,data):
  nonlocal enemy
  sp=uc.reg_read(UC_X86_REG_ESP);b=uc.reg_read(UC_X86_REG_EBP);ret=f.integer(sp);result=0;cleanup=0
  if pc==0x8dda2f:uc.emu_stop();return
  if pc==0x8dd4e7:enemy=(f.integer(b-0x14),f.integer(b-0x40),f.integer(b-0x44),f.integer(b-0x3c));uc.emu_stop();return
  if pc in (0x8dc8f9,0x8dc9fc):outputs.append((1,14,3 if pc==0x8dc8f9 else 0,0,f.integer(b-0x18)));uc.emu_stop();return
  if pc==0x422e20:
   t,v,_,_,_,sub,seed=struct.unpack('<7I',uc.mem_read(sp+4,28));outputs.append((0,t,v,sub,seed));cleanup=28;result=grid+0x1000
  elif pc==0x7aa9b0:
   _,t,v,seed,_=struct.unpack('<5I',uc.mem_read(sp+4,20));outputs.append((1,t,v,0,seed));cleanup=20
  elif pc==0x7cf240:
   result=f.integer(sp+4);uc.mem_write(result,struct.pack('<2f',80,120));cleanup=20
  elif pc==0x7ce950:result=16;cleanup=4
  elif pc==0x7aee40:result=0;cleanup=8
  elif pc==0x718620:result=int(eligible)
  elif pc==0x888de0:cleanup=28
  elif pc!=0x8b1340:raise RuntimeError(hex(pc))
  uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup);uc.reg_write(UC_X86_REG_EIP,ret)
 for pc in (0x8dda2f,0x8dd4e7,0x8dc8f9,0x8dc9fc,0x422e20,0x7aa9b0,0x7cf240,0x7ce950,0x7aee40,0x718620,0x888de0,0x8b1340):u.hook_add(UC_HOOK_CODE,host,begin=pc,end=pc)
 rows=[]
 for eligible in (False,True):
  for seed in [((i+1)*0x9e3779b9)&0xffffffff for i in range(2048)]:
   outputs.clear();enemy=None;f.write(grid+0x14,seed);f.write(grid+0xc,3);sp=n.STACK+0xd000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,grid);u.emu_start(0x8dc6e0,n.STOP,count=20000)
   if enemy:
    t,v,count,state=enemy;rng=n.STACK+0x1000;u.mem_write(rng,struct.pack('<4I',state,5,9,7))
    for i in range(count+1):
     f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,rng);f.run(0x7a7e20)
     if i:outputs.append((0,t,v,0,f.integer(rng)))
   assert outputs,(seed,hex(u.reg_read(UC_X86_REG_EIP)))
   for i,(kind,t,v,sub,childseed) in enumerate(outputs):rows.append([seed,int(eligible),i,len(outputs),kind,t,v,sub,childseed])
 s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(['seed','trapdoor_eligible','ordinal','count','grid','type','variant','subtype','child_seed']);w.writerows(rows);save('outcomes.csv',s.getvalue().encode())
 md=capstone.Cs(3,4);windows=[]
 for name,a,b in [('trigger-contact',0x8db4e0,0x8db5cf),('press-finish-reentry',0x8db6d8,0x8db7dc),('outcomes',0x8dc6e0,0x8dda4b),('animation-update-order',0x8db3a0,0x8db423)]:
  data=pe.get_data(a-0x400000,b-a);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(data,a))+'\n').encode());windows.append(dict(name=name,start=hex(a),end=hex(b),sha256=hashlib.sha256(data).hexdigest()))
 manifest={'executable_sha256':A.M.SHA,'seeds':4096,'spawn_requests':len(rows),'windows':windows,'scope':'Original variant1 choice with stage1/stageType0, supplied trapdoor eligibility, zero existing enemies and free placement. Sound/physical factory endpoints captured. Enemy choice stops before door placement; original local RNG separately advances one anchor draw and each child seed. Full native global geometry, entity birth/scheduler/profile not claimed.','full_native_acceptance':False}
 save('manifest.json',(json.dumps(manifest,indent=2)+'\n').encode());print('PASS4096 choices /',len(rows),'native outcome requests')
if __name__=='__main__':main()
