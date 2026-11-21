#!/usr/bin/env python3
"""Pinned ordinary pool kernels, source chest commit gate, removal and room reset.
Eligibility is supplied true, Bible gate false; complete profiles/modifiers are outside scope.
"""
import argparse,csv,io,json,hashlib,struct,importlib.util,sys
from pathlib import Path
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'scripts/isaac-reference'))
spec=importlib.util.spec_from_file_location('H',ROOT/'scripts/isaac-reference/capture-shop-heart.py');H=importlib.util.module_from_spec(spec);spec.loader.exec_module(H)
IDS=(32,255,1,4,8,10,45,55,58)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 A=H.A;raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=H.pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;b=n.ebp
 out=ROOT/'docs/reports/isaac-first-floor-parity/d14a23-chest-pool-history/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 def table(name,head,rows):
  s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(head);w.writerows(rows);save(name,s.getvalue().encode())
 base=f.HEAP+0x300000;entries=base+0x1000;removed=base+0x2000;seen=base+0x2100
 f.write(base+0x67c,removed);f.write(base+0x68c,seen);f.write(base+0x698,1024)
 def ret(uc,a,size,d):
  sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,int(a==0x6fe950));uc.reg_write(UC_X86_REG_EIP,f.integer(sp));uc.reg_write(UC_X86_REG_ESP,sp+8)
 for a in (0x6fe950,0x700a20):u.hook_add(UC_HOOK_CODE,ret,begin=a,end=a)
 fallbacks=[]
 def fallback(uc,a,size,d):
  sp=uc.reg_read(UC_X86_REG_ESP);fallbacks.append(struct.unpack('<4I',uc.mem_read(sp+4,16)));uc.reg_write(UC_X86_REG_EAX,25);uc.reg_write(UC_X86_REG_EIP,f.integer(sp));uc.reg_write(UC_X86_REG_ESP,sp+20)
 u.hook_add(UC_HOOK_CODE,fallback,begin=0x701230,end=0x701230)
 def masks(at,mask):
  u.mem_write(at,bytes(128))
  for i,item in enumerate(IDS):
   if mask>>i&1:f.write(at+4*(item//32),f.integer(at+4*(item//32))|(1<<(item%32)))
 def mask(at):return sum(int(bool(f.integer(at+4*(item//32))&(1<<(item%32))))<<i for i,item in enumerate(IDS))
 def install(weights,rm,sm,available=True):
  masks(removed,rm);masks(seen,sm)
  for i,item in enumerate(IDS):u.mem_write(entries+24*i,struct.pack('<IffffI',item,1. if i or available else 0.,weights[i],.4 if i<2 else 1.,.1,1))
  for pool,start,end,total in ((8,0 if available else 1,2,2 if available else 1),(0,2,9,7)):
   u.mem_write(base+4+0x34*pool,struct.pack('<fII',float(total),entries+24*start,entries+24*end))
 def state():return [n.read_float(entries+24*i+8) for i in range(9)]+[mask(removed),mask(seen)]
 def kernel(seed,pool,commit):
  fallbacks.clear();flags=0 if commit else 1
  u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x1000);u.reg_write(UC_X86_REG_EDI,base);u.reg_write(UC_X86_REG_ESI,pool);u.reg_write(UC_X86_REG_EBX,seed)
  u.mem_write(b-0xa4,struct.pack('<4I',seed,1,11,6));f.write(b-0x74,flags);f.write(b-0x84,int(commit));f.write(b-0x6d,0);f.write(b-0xa8,0);f.write(b+8,pool);f.write(b+0x14,0)
  u.emu_start(0x7015e9,0x7017e2,count=200000);assert u.reg_read(UC_X86_REG_EIP)==0x7017e2
  item=u.reg_read(UC_X86_REG_ESI);assert item in IDS+(25,)
  if fallbacks:assert fallbacks==[(0,seed,flags,0)]
  return [item,f.integer(b-0xa4),int(bool(fallbacks))]
 seeds=[1,42,0x7fffffff,0x80000000,0xffffffff]+[(i*0x9e3779b9)&0xffffffff for i in range(1,65)]
 scenarios=[([1.]*9,0,0),([.6,.2]+[1.]*7,0,0),([.2,.6]+[1.]*7,0,1),([0.,1.]+[1.]*7,1,0),([1.]*9,0,3),([0.]*9,511,0),([1.]*9,0,511),([1.]*9,5,42)]
 rows=[]
 for available in (False,True):
  for commit in (False,True):
   for pool in (0,8):
    for weights,rm,sm in scenarios:
     for seed in seeds:
      install(weights,rm,sm,available);before=state();decision=kernel(seed,pool,commit);rows.append([pool,seed,int(commit),int(available),*before,*decision,*state()])
 table('native-kernel.csv',['pool','seed','commit','available']+[f'b{i}' for i in range(9)]+['before_removed','before_seen','item','rng_after','fallback']+[f'a{i}' for i in range(9)]+['after_removed','after_seen'],rows)
 # Stateful sequences execute the same kernel, original temporary reset and removal routines.
 transitions=[]
 def call(a,args=()):
  sp=n.STACK+0x9000;u.mem_write(sp,struct.pack('<'+'I'*(len(args)+1),n.STOP,*args));u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,base);u.emu_start(a,n.STOP,count=100000);assert u.reg_read(UC_X86_REG_EIP)==n.STOP
 for sequence in range(12):
  install([1.]*9,0,0)
  for step in range(20):
   before=state();seed=(sequence*0x9e3779b9+step*17+1)&0xffffffff or 1
   op='open';item=0
   if step in (2,5,9,14):op='room';call(0x704a50)
   elif step in (4,11):op='collect';item=IDS[(sequence+step)%9];call(0x701bd0,(item,0,0))
   else:
    decision=kernel(seed,8,True);item=decision[0]
    if decision[2]:item=kernel(seed,0,True)[0]
   transitions.append([sequence,step,op,seed,*before,item,*state()])
 table('native-sequence.csv',['sequence','step','op','seed']+[f'b{i}' for i in range(9)]+['before_removed','before_seen','item']+[f'a{i}' for i in range(9)]+['after_removed','after_seen'],transitions)
 gate=[]
 for commit in (0,1):
  ebx=n.STACK+0xb000;f.write(ebx+0xc,commit);f.write(b-0xa4,f.HEAP);u.reg_write(UC_X86_REG_EBX,ebx);u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_EDI,f.HEAP+0x334);u.reg_write(UC_X86_REG_ESI,0)
  u.emu_start(0x6b1ed3,0x6b1ef9,count=100);gate.append([commit,f.integer(b-0xe8),int(u.reg_read(UC_X86_REG_ESI)==f.HEAP+0x334)])
 assert gate==[[0,1,0],[1,0,1]];table('native-chest-gate.csv',['commit','pool_flags','uses_actor_rng'],gate)
 md=H.capstone.Cs(3,4)
 windows=[]
 for name,a,z in [('picker',0x700c60,0x701003),('ordinary-wrapper',0x7015e9,0x7017e2),('temporary-reset',0x704a50,0x704a8d),('collection-removal',0x701bd0,0x701cb1),('chest-gate',0x6b1ed3,0x6b1ef9),('opening-call',0x6bd63a,0x6bd68e),('room-reset-call',0x7b10e0,0x7b114e),('collection-call',0x6c1238,0x6c1280)]:
  blob=pe.get_data(a-0x400000,z-a);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,a))+'\n').encode());windows.append(dict(name=name,start=hex(a),end=hex(z),sha256=hashlib.sha256(blob).hexdigest()))
 save('manifest.json',(json.dumps(dict(executable_sha256=A.M.SHA,kernel_cases=len(rows),stateful_transitions=len(transitions),chest_gate_cases=len(gate),ids=IDS,windows=windows,scope='Original ordinary RNG/picker/rejection remap/weight update/removal/temp blacklist/fallback-request logic. Source eligibility supplied true and Bible gate false; pool8 fallback request recorded then pool0 kernel executed for stateful sequences. Source room-reset and ordinary collection callsites preserved. Full source pools/profile/character/modifier/callback/factory/scheduler/save equivalence remains open.',full_native_acceptance=False),indent=2)+'\n').encode())
 print('PASS',len(rows),'native pool kernels,',len(transitions),'stateful transitions,',len(gate),'chest commit gates')
if __name__=='__main__':main()
