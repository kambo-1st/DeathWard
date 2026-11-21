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
 f.heap_cursor=f.HEAP;f.allocations.clear();spawns.clear();pools.clear();u.mem_write(b-0x200,bytes(0x200));u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000);u.reg_write(UC_X86_REG_ESI,rng);u.reg_write(UC_X86_REG_EDI,60);u.reg_write(UC_X86_REG_EDX,0);u.reg_write(UC_X86_REG_EAX,f.GAME);u.mem_write(rng,struct.pack('<4I',seed,4,3,17));f.write(b-0xe8,1)
 u.emu_start(0x6b3673,0x6b47d9,count=200000);assert u.reg_read(UC_X86_REG_EIP)==0x6b47d9
 return list(spawns),list(pools),f.integer(rng),f.integer(b-0xc0)

import argparse,csv,io,json,hashlib,capstone
ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
out=ROOT/'docs/reports/isaac-first-floor-parity/d14a20-golden-chests/source';out.mkdir(parents=True,exist_ok=True)
assert hashlib.sha256(A.M.EXE.read_bytes()).hexdigest()==A.M.SHA
def save(name,data):
 if args.check:assert (out/name).read_bytes()==data,name
 else:(out/name).write_bytes(data)
def table(name,head,rows):
 text=io.StringIO();w=csv.writer(text,lineterminator='\n');w.writerow(head);w.writerows(rows);save(name,text.getvalue().encode())
rows=[]
for seed in list(range(1,33))+[(i*0x9e3779b9)&0xffffffff for i in range(1,513)]:
 spawns,pools,after,category=capture(seed)
 assert len(spawns)<=18 and all(v[0]==5 for v in spawns)
 assert all(p[0]==8 for p in pools)
 padded=spawns+[(0,0,0,0,0)]*(18-len(spawns))
 rows.append([seed,category,pools[0][1] if pools else 0,after,len(spawns),*[x for p in padded for x in p[1:4]]])
table('native-contents.csv',['seed','category','pool_seed','after','count']+[f'{k}{i}' for i in range(18) for k in ('variant','subtype','seed')],rows)
# Ordinary admitted collision dispatch: original subtype guard + UseKey.
opened=[]
for count in (0,1,2,5,98,99):
 for gold in (0,1):
  for subtype in (0,1):
   f.write(actor+0x2c,60);f.write(actor+0x30,subtype);u.mem_write(actor+0x47f,b'\0');f.write(n.PLAYER+0x12ac,count);u.mem_write(n.PLAYER+0x12b0,bytes([gold]));u.reg_write(UC_X86_REG_ESI,actor);u.reg_write(UC_X86_REG_EDI,n.PLAYER);u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000)
   hooks=[u.hook_add(UC_HOOK_CODE,lambda uc,a,size,data:uc.emu_stop(),begin=a,end=a) for a in (0x6c1ec5,0x6c1f4c)]
   u.emu_start(0x6c1e6f,n.STOP,count=200000)
   ok=u.reg_read(UC_X86_REG_EIP)==0x6c1ec5
   for hook in hooks:u.hook_del(hook)
   assert ok==bool(subtype and (gold or count))
   opened.append([count,gold,subtype,int(ok),f.integer(n.PLAYER+0x12ac)])
table('native-opening.csv',['keys','gold','subtype','opens','after_keys'],opened)
pe=pefile.PE(str(A.M.EXE));md=capstone.Cs(3,4)
for name,a,z in [('contents',0x6b3673,0x6b47d9),('opening',0x6c1e60,0x6c1ed7)]:
 save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(pe.get_data(a-0x400000,z-a),a))+'\n').encode())
save('manifest.json',(json.dumps({'executable_sha256':A.M.SHA,'contents_cases':len(rows),'opening_cases':len(opened),'scope':'Native golden variant60 contents with ordinary empty-inventory state and supplied DropRNG4/3/17. Original weighted selection, batch counts, query helpers and RNG execute. Append is observed instead of world spawning. Pool8 call is recorded and explicitly returns supported Screw255; complete native pool eligibility/depletion is NOT executed. Opening stops before TryOpenChest and skips earlier collision callbacks.','weights':{'trinket':10,'ordinary_chest':1,'golden_chest':1,'card':10,'collectible':20,'pickup_batches':58},'full_native_acceptance':False},indent=2)+'\n').encode())
# Preserve the pinned pool8 provenance and the complete source87 record.
import xml.etree.ElementTree as ET
source=ROOT/'reference/isaac-repentance-1.7.9b/extracted/repentance/resources-dlc3'
xml=source/'itempools.xml';pool=next(p for p in ET.parse(xml).getroot() if p.get('Name')=='goldenChest')
assert any(x.get('Id')=='255' and x.get('Weight')=='1' for x in pool)
save('golden-pool.json',(json.dumps({'source':str(xml.relative_to(ROOT)),'sha256':hashlib.sha256(xml.read_bytes()).hexdigest(),'source_pool':8,'entries':[dict(x.attrib) for x in pool],'enabled_subset':[255],'full_pool':False},indent=2)+'\n').encode())
blob=(source/'rooms/01.basement.stb').read_bytes();assert hashlib.sha256(blob).hexdigest()=='524406fcb10c6275995292c0bd024cfc43d3d30c32b233e55d4d514573d963b0'
offset=8
count=struct.unpack_from('<I',blob,4)[0]
def take(fmt):
 global offset
 value=struct.unpack_from(fmt,blob,offset);offset+=struct.calcsize(fmt);return value
for _ in range(count):
 kind,variant,subtype,difficulty,n=take('<IIIBH');offset+=n
 weight,width,height,shape,doors,stacks=take('<fBBBBH');door_records=[take('<hh?') for i in range(doors)]
 slots=[]
 for i in range(stacks):
  x,y,n=take('<hhB');slots.append({'x':x,'y':y,'ordinal':i,'choices':[take('<HHHf') for j in range(n)]})
 if (kind,variant,subtype)==(1,87,0):
  assert slots==[{'x':6,'y':3,'ordinal':0,'choices':[(5,60,0,1.)]}]
  save('source-room.json',(json.dumps({'source':'rooms/01.basement.stb','sha256':hashlib.sha256(blob).hexdigest(),'type':kind,'variant':variant,'subtype':subtype,'difficulty':difficulty,'weight':weight,'width':width,'height':height,'shape':shape,'doors':door_records,'slots':slots},indent=2)+'\n').encode())
print('PASS',len(rows),'native contents /',len(opened),'opening cases')
