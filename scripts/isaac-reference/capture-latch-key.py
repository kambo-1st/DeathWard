#!/usr/bin/env python3
"""Pinned Latch Key stat, new-pickup requests and expanded supported golden pool.
Read-only source; physical position/factory and profile queries are supplied hosts.
"""
import argparse,csv,io,json,hashlib,struct,importlib.util,sys,xml.etree.ElementTree as ET
from pathlib import Path
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'scripts/isaac-reference'))
spec=importlib.util.spec_from_file_location('H',ROOT/'scripts/isaac-reference/capture-shop-heart.py');H=importlib.util.module_from_spec(spec);spec.loader.exec_module(H)
IDS=(32,255,1,4,8,10,45,55,58,196,343)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 A=H.A;raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=H.pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;b=n.ebp
 out=ROOT/'docs/reports/isaac-first-floor-parity/d14a25-latch-key/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 def table(name,head,rows):
  s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(head);w.writerows(rows);save(name,s.getvalue().encode())
 def frame():
  u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x1000);u.reg_write(UC_X86_REG_EDI,n.PLAYER);u.reg_write(UC_X86_REG_EAX,n.PLAYER);f.write(b-0x428,n.PLAYER);n.write_float(b-0x438,0)
 def block(a,z):u.emu_start(a,z,count=500000);assert u.reg_read(UC_X86_REG_EIP)==z
 luck=[]
 for base in (-10,-2,-.5,0,.25,1,4,10):
  for copies in (0,1,2,5,8):
   f.write(f.ITEMS+0xf1000+343*4,copies)
   frame();n.write_float(b-0x42c,base);u.reg_write(UC_X86_REG_EAX,0)
   block(0x739c75,0x739cba)
   value=n.read_float(b-0x42c);assert value==base+copies
   luck.append([base,copies,value])
 table('native-luck.csv',['base','copies','luck'],luck)
 # Actual common fresh-pickup health gate and ordinary source health API.
 spec=importlib.util.spec_from_file_location('health',ROOT/'scripts/isaac-reference/analyze-player-health.py');HH=importlib.util.module_from_spec(spec);spec.loader.exec_module(HH)
 hf=HH.NativeHealth(pe);hn=hf.native;hu=hf.u;hb=hn.ebp;hp=hf.player;meta=hf.ITEMS+0xe0000;health=[]
 for cap in (0,6,20,24):
  for soul in sorted(set(x for x in (0,1,2,3,24-cap) if x<=24-cap)):
   for fresh in (0,1):
    hf.reset();hf.write(hp+0x1290,cap);hf.write(hp+0x1294,cap);hf.write(hp+0x129c,soul)
    hu.mem_write(meta,bytes(256));hf.write(meta+0x60,2);hf.write(hb-0x48,meta);hu.mem_write(hb+0x10,bytes([fresh]));hu.reg_write(UC_X86_REG_EBP,hb);hu.reg_write(UC_X86_REG_ESP,hb-0x1000);hu.reg_write(UC_X86_REG_ESI,hp)
    hf.run(0x72b689,0x72b752);after=hf.snapshot()
    assert after['max_red']==cap and after['red']==cap and after['soul']==min(soul+2*fresh,24-cap),(cap,soul,fresh,after)
    health.append([cap,soul,fresh,after['soul']])
 table('native-health.csv',['red_capacity','soul_before','fresh','soul_after'],health)
 # Execute the real ID343 dispatch and its fresh-pickup gate, RNG, two requests.
 spawn=[];positions=[];rng=f.HEAP+0x1000
 def host(uc,a,size,data):
  sp=uc.reg_read(UC_X86_REG_ESP);ret=f.integer(sp)
  if a==0x7cf240:
   params=struct.unpack('<5I',uc.mem_read(sp+4,20));positions.append(params);result=params[0];uc.mem_write(result,struct.pack('<2f',100.,200.));retbytes=20
  else:
   values=struct.unpack('<7I',uc.mem_read(sp+4,28));spawn.append(values);result=f.HEAP+0x10000+len(spawn)*0x1000;retbytes=28
  uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4+retbytes);uc.reg_write(UC_X86_REG_EIP,ret)
 for a in (0x7cf240,0x422e20):u.hook_add(UC_HOOK_CODE,host,begin=a,end=a)
 dispatch_index=pe.get_data(0x72e754-0x400000+343-313,1)[0];dispatch=struct.unpack('<I',pe.get_data(0x72e6f4-0x400000+dispatch_index*4,4))[0];assert dispatch==0x72c43b
 requests=[]
 for seed in [1,42,0xffffffff]+[(i*0x9e3779b9)&0xffffffff for i in range(1,30)]:
  for fresh in (0,1):
   spawn.clear();positions.clear();u.mem_write(rng,struct.pack('<4I',seed,1,11,6));f.write(n.PLAYER+0x1698,rng-343*16);f.write(n.PLAYER+0x2c,0);f.write(b-0x4c,343)
   frame();u.reg_write(UC_X86_REG_ESI,n.PLAYER);u.mem_write(b+0x10,bytes([fresh]));block(0x72b944,0x72e057)
   assert len(spawn)==2*fresh and len(positions)==2*fresh
   assert all(v[0:2]==(5,30) and v[3]==0xc02fec and v[4]==n.PLAYER and v[5]==0 for v in spawn)
   assert struct.unpack('<2f',u.mem_read(0xc02fec,8))==(0.,0.)
   assert all(v[1]==n.PLAYER+0x294 and v[2:]==(0x42200000,0,0) for v in positions)
   expected=seed;row=[seed,fresh,len(spawn)]
   for i in range(2):
    if fresh:
     expected^=expected>>1;expected^=(expected<<11)&0xffffffff;expected^=expected>>6
     assert spawn[i][6]==expected and f.integer(f.HEAP+0x10000+(i+1)*0x1000+0x4a0)==i
     row.extend([spawn[i][0],spawn[i][1],spawn[i][5],spawn[i][6],i])
    else:row.extend([0]*5)
   assert f.integer(rng)==expected;requests.append(row+[expected])
 table('native-pickup.csv',['seed','fresh','count','type0','variant0','subtype0','seed0','ordinal0','type1','variant1','subtype1','seed1','ordinal1','rng_after'],requests)
 # Subtype0 requests require the ordinary source resolver. Gates/profile supplied.
 resolver=A.NativeAwards(pe,raw);resolved=[]
 request_seeds=[r[6] for r in requests if r[1]]+[r[11] for r in requests if r[1]]
 for seed in request_seeds+[(i*0x9e3779b9)&0xffffffff for i in range(1,1025)]:
  variant,subtype=resolver.pickup(seed,30,False);assert variant==30 and subtype in (1,2)
  resolved.append([seed,subtype])
 table('native-key-resolver.csv',['seed','subtype'],resolved)
 # Native numeric pool kernel, with source XML order32/196/255/343 and omitted disabled entries.
 base=f.HEAP+0x300000;entries=base+0x1000;removed=base+0x2000;seen=base+0x2100
 f.write(base+0x67c,removed);f.write(base+0x68c,seen);f.write(base+0x698,1024)
 def query(uc,a,size,data):
  sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,int(a==0x6fe950));uc.reg_write(UC_X86_REG_EIP,f.integer(sp));uc.reg_write(UC_X86_REG_ESP,sp+8)
 for a in (0x6fe950,0x700a20):u.hook_add(UC_HOOK_CODE,query,begin=a,end=a)
 fallbacks=[]
 def fallback(uc,a,size,data):
  sp=uc.reg_read(UC_X86_REG_ESP);fallbacks.append(struct.unpack('<4I',uc.mem_read(sp+4,16)));uc.reg_write(UC_X86_REG_EAX,25);uc.reg_write(UC_X86_REG_EIP,f.integer(sp));uc.reg_write(UC_X86_REG_ESP,sp+20)
 u.hook_add(UC_HOOK_CODE,fallback,begin=0x701230,end=0x701230)
 def mask(at):return sum(int(bool(f.integer(at+4*(item//32))&(1<<(item%32))))<<i for i,item in enumerate(IDS))
 rows=[]
 scenarios=[([1.]*11,0,0),([.6,.2]+[1.]*7+[.6,.2],0,0),([.2,.6]+[1.]*7+[.2,.6],0,1),([1.]*11,0,515),([0.]*11,2047,0),([1.]*11,513,2)]
 for hanger in (False,True):
  for sq,latch in __import__("itertools").product((False,True),repeat=2):
   order=([0] if hanger else [])+([9] if sq else [])+[1]+([10] if latch else [])
   for commit in (False,True):
    for weights,rm,sm in scenarios:
     for seed in [1,42,0x7fffffff,0xffffffff]+[(i*0x9e3779b9)&0xffffffff for i in range(1,33)]:
      for at,m in ((removed,rm),(seen,sm)):
       u.mem_write(at,bytes(128))
       for i,item in enumerate(IDS):
        if m>>i&1:f.write(at+4*(item//32),f.integer(at+4*(item//32))|(1<<(item%32)))
      for slot,i in enumerate(order):u.mem_write(entries+24*slot,struct.pack('<IffffI',IDS[i],1.,weights[i],.4,.1,1))
      u.mem_write(base+4+0x34*8,struct.pack('<fII',float(len(order)),entries,entries+24*len(order)))
      frame();u.reg_write(UC_X86_REG_EDI,base);u.reg_write(UC_X86_REG_ESI,8);u.reg_write(UC_X86_REG_EBX,seed)
      flags=0 if commit else 1;u.mem_write(b-0xa4,struct.pack('<4I',seed,1,11,6));f.write(b-0x74,flags);f.write(b-0x84,int(commit));f.write(b-0x6d,0);f.write(b-0xa8,0);f.write(b+8,8);f.write(b+0x14,0);fallbacks.clear();block(0x7015e9,0x7017e2)
      if fallbacks:assert fallbacks==[(0,seed,flags,0)]
      after=weights.copy()
      for slot,i in enumerate(order):after[i]=n.read_float(entries+24*slot+8)
      rows.append([seed,int(commit),int(hanger),int(sq),int(latch),*weights,rm,sm,u.reg_read(UC_X86_REG_ESI),f.integer(b-0xa4),int(bool(fallbacks)),*after,mask(removed),mask(seen)])
 table('native-pool.csv',['seed','commit','hanger','squeezy','latch']+[f'b{i}' for i in range(11)]+['before_removed','before_seen','item','rng_after','fallback']+[f'a{i}' for i in range(11)]+['after_removed','after_seen'],rows)
 source=ROOT/'reference/isaac-repentance-1.7.9b/extracted/repentance/resources-dlc3'
 item=next(e for e in ET.parse(source/'items.xml').getroot() if e.tag=='passive' and e.get('id')=='343');pool=next(p for p in ET.parse(source/'itempools.xml').getroot() if p.get('Name')=='goldenChest');entry=next(e for e in pool if e.get('Id')=='343')
 assert item.get('cache')=='luck' and item.get('achievement') is None
 windows=[];md=H.capstone.Cs(3,4)
 for name,a,z in [('luck-group',0x739c75,0x739cba),('health-gate',0x72b689,0x72b752),('dispatch-high',0x72c332,0x72c363),('pickup-dispatch',0x72b944,0x72b995),('pickup-requests',0x72c43b,0x72c4e5)]:
  blob=pe.get_data(a-0x400000,z-a);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,a))+'\n').encode());windows.append(dict(name=name,start=hex(a),end=hex(z),sha256=hashlib.sha256(blob).hexdigest()))
 save('manifest.json',(json.dumps(dict(executable_sha256=A.M.SHA,item=dict(item.attrib),golden_pool_entry=dict(entry.attrib),luck_cases=len(luck),health_cases=len(health),pickup_cases=len(requests),pool_cases=len(rows),key_resolver_cases=len(resolved),dispatch=hex(dispatch),windows=windows,xml_sha256={x:hashlib.sha256((source/x).read_bytes()).hexdigest() for x in ('items.xml','itempools.xml')},scope='Original supported stat queries/group/curve with ordinary supplied base; original item343 dispatch/new-pickup gate/count/seed/ordinal and key5.30.0 requests plus ordinary key subtype resolver (charged unlock off) with room position and actor factory hosted. Original reduced-weight kernel with restricted32/196/255/343 entries, profile supplied eligible/Bible off. Full cache/callback/profile/character/modifier/factory/physics/global seed and complete pool acceptance remain open.',full_native_acceptance=False),indent=2)+'\n').encode())
 print('PASS',len(luck),'native Luck,',len(health),'health,',len(requests),'pickup requests,',len(resolved),'key resolver,',len(rows),'restricted pool cases')
if __name__=='__main__':main()
