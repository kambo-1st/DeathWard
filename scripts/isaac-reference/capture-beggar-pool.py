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
IDS=(22,23,24,25,26,195)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 A=H.A;raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=H.pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;b=n.ebp
 out=ROOT/'docs/reports/isaac-first-floor-parity/d14a30-coin-beggar/source';out.mkdir(parents=True,exist_ok=True)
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
  for i,item in enumerate(IDS):u.mem_write(entries+24*i,struct.pack('<IffffI',item,1.,weights[i],.5,.1,1))
  for pool,start,end,total in ((10,0,6,6),):
   u.mem_write(base+4+0x34*pool,struct.pack('<fII',float(total),entries+24*start,entries+24*end))
 def state():return [n.read_float(entries+24*i+8) for i in range(6)]+[mask(removed),mask(seen)]
 def kernel(seed,pool,commit):
  fallbacks.clear();flags=0 if commit else 1
  u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x1000);u.reg_write(UC_X86_REG_EDI,base);u.reg_write(UC_X86_REG_ESI,pool);u.reg_write(UC_X86_REG_EBX,seed)
  u.mem_write(b-0xa4,struct.pack('<4I',seed,1,11,6));f.write(b-0x74,flags);f.write(b-0x84,int(commit));f.write(b-0x6d,0);f.write(b-0xa8,0);f.write(b+8,pool);f.write(b+0x14,0)
  u.emu_start(0x7015e9,0x7017e2,count=200000);assert u.reg_read(UC_X86_REG_EIP)==0x7017e2
  item=u.reg_read(UC_X86_REG_ESI);assert item in IDS+(25,)
  if fallbacks:assert fallbacks==[(0,seed,flags,0)]
  return [item,f.integer(b-0xa4),int(bool(fallbacks))]
 seeds=[1,42,0x7fffffff,0x80000000,0xffffffff]+[(i*0x9e3779b9)&0xffffffff for i in range(1,65)]
 rows=[]
 for weights,rm,sm in [([1.]*6,0,0),([.5,1,.5,1,.5,1],0,0),([0,0,.5,1,1,1],3,4),([1.]*6,0,63),([0.]*6,63,0),([1.]*6,21,10)]:
  for seed in seeds:
   install(weights,rm,sm);before=state();decision=kernel(seed,10,True);rows.append([seed,*before,decision[0],*state()])
 table('native-pool.csv',['seed']+[f'b{i}' for i in range(6)]+['before_removed','before_seen','item']+[f'a{i}' for i in range(6)]+['after_removed','after_seen'],rows)
 save('pool-manifest.json',(json.dumps(dict(executable_sha256=A.M.SHA,cases=len(rows),ids=IDS,pool=10,weights='1/.5/.1',scope='Original numeric pool kernel with six supplied eligible items. Full 27-item pool/profile/eligibility not claimed.',full_native_acceptance=False),indent=2)+'\n').encode())
 import xml.etree.ElementTree as ET
 refs=ROOT/'reference/isaac-repentance-1.7.9b/extracted/repentance/resources-dlc3'
 foods=[dict(e.attrib) for e in ET.parse(refs/'items.xml').getroot() if e.tag=='passive' and e.get('id') in {'22','23','24','25','26'}]
 assert len(foods)==5 and all(e['hearts']=='4' and e['maxhearts']=='2' for e in foods)
 pool=list(ET.parse(refs/'itempools.xml').getroot())[10]
 assert len(pool)==27 and all(float(e.attrib['Weight'])==1 and float(e.attrib['DecreaseBy'])==.5 and float(e.attrib['RemoveOn'])==.1 for e in pool)
 save('source-food-pool.json',(json.dumps(dict(foods=foods,pool10=dict(pool.attrib),entries=[dict(e.attrib) for e in pool],supported_items=IDS,source_sha256={name:hashlib.sha256((refs/name).read_bytes()).hexdigest() for name in ('items.xml','itempools.xml')}),indent=2)+'\n').encode())
 print('PASS',len(rows),'native supported beggar pool comparisons')
if __name__=='__main__':main()
