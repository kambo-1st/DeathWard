#!/usr/bin/env python3
import sys,struct,importlib.util
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'scripts/isaac-reference'))
spec=importlib.util.spec_from_file_location('A',ROOT/'scripts/isaac-reference/analyze-room-awards.py');A=importlib.util.module_from_spec(spec);spec.loader.exec_module(A)
import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
f=A.NativeAwards(pefile.PE(str(A.M.EXE)),A.M.EXE.read_bytes());u=f.u;n=f.n;b=n.ebp;actor=f.HEAP+0x300000;rng=actor+0x334
spawns=[];pools=[]
def append(u,addr,size,data):
 sp=u.reg_read(UC_X86_REG_ESP);spawns.append(struct.unpack('<5I',u.mem_read(sp+4,20)));u.reg_write(UC_X86_REG_EAX,0);u.reg_write(UC_X86_REG_EIP,f.integer(sp));u.reg_write(UC_X86_REG_ESP,sp+24)
def pool(u,addr,size,data):
 sp=u.reg_read(UC_X86_REG_ESP);pools.append(struct.unpack('<4I',u.mem_read(sp+4,16)));u.reg_write(UC_X86_REG_EAX,255);u.reg_write(UC_X86_REG_EIP,f.integer(sp));u.reg_write(UC_X86_REG_ESP,sp+20)
u.hook_add(UC_HOOK_CODE,append,begin=0x68f5d0,end=0x68f5d0);u.hook_add(UC_HOOK_CODE,pool,begin=0x701230,end=0x701230)
def capture(seed):
 f.heap_cursor=f.HEAP;f.allocations.clear();spawns.clear();pools.clear();u.mem_write(b-0x200,bytes(0x200));u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000);u.reg_write(UC_X86_REG_ESI,rng);u.reg_write(UC_X86_REG_EDI,50);u.reg_write(UC_X86_REG_EDX,0);u.reg_write(UC_X86_REG_EAX,f.GAME);u.mem_write(rng,struct.pack('<4I',seed,4,3,17));f.write(b-0xe8,1)
 u.emu_start(0x6b3673,0x6b47d9,count=200000);assert u.reg_read(UC_X86_REG_EIP)==0x6b47d9
 return list(spawns),list(pools),f.integer(rng),f.integer(b-0xc0)

import argparse,csv,io,json,hashlib,capstone
ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
out=ROOT/'docs/reports/isaac-first-floor-parity/d14a21-wooden-chest-loot/source';out.mkdir(parents=True,exist_ok=True)
assert hashlib.sha256(A.M.EXE.read_bytes()).hexdigest()==A.M.SHA
def save(name,data):
 if args.check:assert (out/name).read_bytes()==data,name
 else:(out/name).write_bytes(data)
rows=[]
for seed in list(range(1,33))+[(i*0x9e3779b9)&0xffffffff for i in range(1,513)]:
 spawns,pools,after,category=capture(seed)
 assert len(spawns)<=9 and all(v[0]==5 for v in spawns) and not pools
 padded=spawns+[(0,0,0,0,0)]*(9-len(spawns))
 rows.append([seed,category,after,len(spawns),*[x for p in padded for x in p[1:4]]])
text=io.StringIO();w=csv.writer(text,lineterminator='\n');w.writerow(['seed','category','after','count']+[f'{k}{i}' for i in range(9) for k in ('variant','subtype','seed')]);w.writerows(rows);save('native-contents.csv',text.getvalue().encode())
pe=pefile.PE(str(A.M.EXE));md=capstone.Cs(3,4)
a,z=0x6b3673,0x6b47d9
save('contents.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(pe.get_data(a-0x400000,z-a),a))+'\n').encode())
save('manifest.json',(json.dumps({'executable_sha256':A.M.SHA,'contents_cases':len(rows),'scope':'Original ordinary wooden variant50 selector and ordered content requests with supplied DropRNG4/3/17 and ordinary empty inventory. Original RNG, weighted selector and modifier queries execute. Append observes requests instead of world spawning; no pool requests occur. Full factory/subtype/pill/trinket pools, opening wrappers, animation/physics and global state remain outside this capture.','weights':{'trinket':10,'ordinary_chest':1,'golden_chest':1,'pill':10,'pickup_batches':78},'full_native_acceptance':False},indent=2)+'\n').encode())
from collections import Counter
print('PASS',len(rows),'native wooden contents; categories',dict(Counter(r[1] for r in rows)))
