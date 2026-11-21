#!/usr/bin/env python3
"""Bounded installed1.7.9b TNT hit/countdown and Basement alternate-rock drop kernels."""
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
 out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a36-sacrifice-rocks-tnt/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 def table(name,cols,rows):
  s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(cols);w.writerows(rows);save(name,s.getvalue().encode())
 draw=0;stopped=0;blast_args=[]
 def host(uc,pc,size,data):
  nonlocal stopped
  if pc in (0x6ee3b2,0x6ebdc6,0x6ec183,0x6ecfa2):stopped=pc;uc.emu_stop();return
  sp=uc.reg_read(UC_X86_REG_ESP);ret=f.integer(sp)
  if pc==0x6d1750:
   blast_args.extend(struct.unpack('<2f',uc.mem_read(sp+8,8)));blast_args.append(f.integer(sp+40));uc.emu_stop();return
  if pc==0x6dae90:
   result=f.integer(sp+4);uc.mem_write(result,struct.pack('<2f',0,0));cleanup=4
   uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup);uc.reg_write(UC_X86_REG_EIP,ret);return
  result,cleanup=(draw,0) if pc==0x6c3d90 else (0,8) if pc==0x4054f0 else (0,4) if pc==0x405640 else (0,12)
  uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup);uc.reg_write(UC_X86_REG_EIP,ret)
 for pc in (0x6c3d90,0x4054f0,0x405640,0x701bd0,0x6ee3b2,0x6ebdc6,0x6ec183,0x6ecfa2,0x6dae90,0x6d1750):u.hook_add(UC_HOOK_CODE,host,begin=pc,end=pc)
 def call(pc,words=()):
  sp=n.STACK+0xd000;u.mem_write(sp,struct.pack('<'+'I'*(len(words)+1),n.STOP,*words));u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,grid);f.run(pc)
 rows=[]
 for state in range(5):
  for damage in (0,1,2,4,50):
   for draw in (0,1,2,3,41,0xffffffff):
    f.write(grid+0xc,state);call(0x6ee720,(damage,));rows.append([state,damage,draw,f.integer(grid+0xc),u.reg_read(UC_X86_REG_EAX)&255])
 table('tnt-hits.csv',['state','grid_damage','random','after','accepted'],rows)
 updates=[]
 for state in range(5):
  f.write(grid+0xc,state);f.write(grid+0x154,3)
  for tick in range(1,4):
   stopped=0;sp=n.STACK+0xd000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,grid);u.emu_start(0x6ee310,n.STOP,count=10000)
   updates.append([state,tick,f.integer(grid+0x154),f.integer(grid+0x3c),int(stopped==0x6ee3b2)])
 table('tnt-countdown.csv',['state','tick','countdown','collision','explodes'],updates)
 # Supplied ordinary profile: Basement backdrop1, no held modifiers, Quarter
 # and Swallowed Penny unavailable. Original gates/RNG/count selection execute.
 u.reg_write(UC_X86_REG_ESP,n.STACK+0xc000);u.reg_write(UC_X86_REG_EBX,grid);u.emu_start(0x6ee643,n.STOP,count=1000)
 assert blast_args==[100.,75.,0x1004],blast_args
 save('tnt-blast-arguments.json',(json.dumps(dict(damage=blast_args[0],radius=blast_args[1],flags=hex(blast_args[2])))+'\n').encode())
 for amount in (1,4,100):
  f.write(grid+0xc,1);call(0x6dad60,(amount,));assert f.integer(grid+0xc)==1 and u.reg_read(UC_X86_REG_EAX)&255==0
 rows=[];f.write(f.GAME+0x1a5cc+0x78c,f.MANAGER);f.write(f.GAME+0x1ad58,f.MANAGER)
 for seed in [((i+1)*0x9e3779b9)&0xffffffff for i in range(4096)]:
  u.mem_write(b-0x2000,bytes(0x2200));u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000);u.reg_write(UC_X86_REG_EBX,seed);u.reg_write(UC_X86_REG_EDI,grid)
  for offset,value in [(-0x4c,6),(-0x64,1),(-0x8c,1),(-0x5c,5),(-0x58,9),(-0x48,7),(-0x54,7),(-0x60,seed),(-0x6c,f.GAME+0x1a5cc),(0x14,1)]:f.write(b+offset,value)
  stopped=0;u.emu_start(0x6eb8ff,n.STOP,count=10000);assert stopped in (0x6ebdc6,0x6ec183,0x6ecfa2),hex(u.reg_read(UC_X86_REG_EIP))
  count=u.reg_read(UC_X86_REG_ESI) if stopped!=0x6ecfa2 else 0
  rows.append([seed,20 if stopped==0x6ebdc6 else 85 if stopped==0x6ec183 else 0,count,f.integer(b-0x60)])
 table('alt-drops.csv',['seed','kind','count','after'],rows)
 md=capstone.Cs(3,4);windows=[]
 for name,start,end in [('rock-destroy',0x6e93e0,0x6e96a0),('rock-hit',0x6dad60,0x6dad65),('tnt-hit',0x6ee720,0x6ee771),('tnt-countdown',0x6ee310,0x6ee3b2),('tnt-blast',0x6ee623,0x6ee6d7),('tnt-init-timer',0x6ee2d9,0x6ee2f2),('tnt-destroy',0x6ee780,0x6ee85f),('tnt-profile-drops',0x6ee920,0x6eea46),('alt-kind',0x6e8bc0,0x6e8c09),('alt-rare-gates',0x6eb8ff,0x6ebd50),('alt-outcome',0x6ebd50,0x6ebdc6),('alt-spiders',0x6ec150,0x6ec1e1)]:
  blob=pe.get_data(start-0x400000,end-start);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,start))+'\n').encode());windows.append(dict(name=name,start=hex(start),end=hex(end),sha256=hashlib.sha256(blob).hexdigest()))
 manifest=dict(executable_sha256=A.M.SHA,tnt_hit_cases=150,tnt_update_cases=15,alt_drop_cases=len(rows),windows=windows,source_tnt_damage=100,source_tnt_radius=75,source_tnt_flags='0x1004',scope='TNT hit uses supplied global draws; update supplies unfinished animation endpoints and stops before world explosion. Original blast-argument construction executes to a captured explosion endpoint; rare-drop gates are disassembly evidence. Three ordinary rock hit calls reject damage. Alternate-rock original Basement outcome kernel with Quarter/Swallowed Penny availability off and no held modifiers; stops before physical actor birth. Native factory/global seeds/profile/throw/geometry/full scheduling not claimed.',full_native_acceptance=False)
 save('manifest.json',(json.dumps(manifest,indent=2)+'\n').encode());print('PASS150 TNT hit,15 countdown,4096 alternate-rock drop cases')
if __name__=='__main__':main()
