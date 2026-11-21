#!/usr/bin/env python3
"""Ordinary Hanger/Onion/Screw contributions and supplied two-entry gold pool."""
import argparse,csv,hashlib,importlib.util,io,json,struct,xml.etree.ElementTree as ET
from pathlib import Path
from unicorn import UC_HOOK_CODE
spec=importlib.util.spec_from_file_location('heart',Path(__file__).with_name('capture-shop-heart.py'))
H=importlib.util.module_from_spec(spec);spec.loader.exec_module(H)
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 A=H.A;raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
 pe=H.pefile.PE(data=raw);f=A.NativeAwards(pe,raw);u=f.u;n=f.n;b=n.ebp
 out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a22-wire-coat-hanger/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,data):
  if args.check:assert (out/name).read_bytes()==data,name
  else:(out/name).write_bytes(data)
 def table(name,head,rows):
  s=io.StringIO();w=csv.writer(s,lineterminator='\n');w.writerow(head);w.writerows(rows);save(name,s.getvalue().encode())
 def frame():
  u.reg_write(H.UC_X86_REG_EBP,b);u.reg_write(H.UC_X86_REG_ESP,b-0x1000);f.write(b-0x428,n.PLAYER)
 def block(a,z):
  u.emu_start(a,z,count=500000);assert u.reg_read(H.UC_X86_REG_EIP)==z
 tears=[]
 for base in (-8,-2,-1,-.7,-.5,-.2,0,.3,1,2,4,8):
  for hanger in (0,1,2,5,8):
   for onion in (0,1,3):
    for screw in (0,1,2):
     for item,count in ((32,hanger),(1,onion),(255,screw)):f.write(f.ITEMS+0xf1000+item*4,count)
     frame();u.reg_write(H.UC_X86_REG_EAX,n.PLAYER);u.reg_write(H.UC_X86_REG_EDI,n.PLAYER);n.write_float(b-0x438,0)
     block(0x72f922,0x72fb7c);group=n.read_float(b-0x42c)
     assert abs(group-.7*(hanger+onion))<.000002,(hanger,onion,group)
     frame();u.reg_write(H.UC_X86_REG_EDI,n.PLAYER);u.reg_write(H.UC_X86_REG_EAX,0);u.reg_write(H.UC_X86_REG_ESI,0)
     block(0x72fbcd,0x72fc21);contribution=n.read_float(b-0x42c)
     assert abs(contribution-(.7*(hanger+onion)+.5*screw))<.000002
     total=struct.unpack('<f',struct.pack('<f',base+contribution))[0]
     frame();u.reg_write(H.UC_X86_REG_EDI,n.PLAYER);n.write_float(b-0x448,total);n.xmm(H.UC_X86_REG_XMM1,total);n.xmm(H.UC_X86_REG_XMM0,1)
     block(0x73006a,0x730143);rate=struct.unpack('<f',struct.pack('<I',u.reg_read(H.UC_X86_REG_XMM1)&0xffffffff))[0]
     tears.append([base,hanger,onion,screw,contribution,total,n.read_float(b-0x448),rate])
 table('native-tears.csv',['base_raw','hanger','onion','screw','contribution','total_raw','delay','rate'],tears)
 # Original numeric choice under explicitly supplied eligible subgroup. Stops
 # before config eligibility/profile/history/depletion; these are not emulated.
 poolbase=f.HEAP+0x300000;pool=poolbase+4+0x34*8;entries=poolbase+0x1000
 u.mem_write(pool,struct.pack('<fII',2.,entries,entries+48))
 for i,item in enumerate((32,255)):u.mem_write(entries+i*24,struct.pack('<IfffII',item,1.,1.,.1,1,0))
 seeds=[1,42,0x7fffffff,0x80000000,0xffffffff]+[(i*0x9e3779b9)&0xffffffff for i in range(1,513)]
 def undo(word,shift,left=False):
  value=word
  for _ in range(32):value=(word^((value<<shift) if left else (value>>shift)))&0xffffffff
  return value
 for word in (0x7fffffbf,0x7fffffc0,0x7fffffff,0x80000000,0xffffff7f,0xffffff80,0xffffffff):seeds.append(undo(undo(undo(word,6),11,True),1))
 choices=[]
 for seed in seeds:
  frame();u.reg_write(H.UC_X86_REG_EDI,poolbase);u.reg_write(H.UC_X86_REG_ESI,8);u.mem_write(b-0xa4,struct.pack('<4I',seed,1,11,6));f.write(b-0x74,0)
  block(0x7015e9,0x70160f);after=f.integer(b-0xa4)
  sp=n.STACK+0x9000;u.mem_write(sp,struct.pack('<3I',n.STOP,pool,0));u.reg_write(H.UC_X86_REG_ESP,sp);u.reg_write(H.UC_X86_REG_ECX,poolbase)
  hook=u.hook_add(UC_HOOK_CODE,lambda uc,a,size,data:uc.emu_stop(),begin=0x700ce1,end=0x700ce1)
  u.emu_start(0x700c60,n.STOP,count=10000);u.hook_del(hook)
  pc=u.reg_read(H.UC_X86_REG_EIP);assert pc in (0x700ce1,n.STOP)
  chosen=f.integer(u.reg_read(H.UC_X86_REG_ESI)) if pc==0x700ce1 else 0
  assert chosen in (0,32,255);choices.append([seed,after,chosen])
 table('native-choice.csv',['seed','rng_after','item'],choices)
 source=A.M.ROOT/'reference/isaac-repentance-1.7.9b/extracted/repentance/resources-dlc3'
 item=next(e for e in ET.parse(source/'items.xml').getroot() if e.tag=='passive' and e.get('id')=='32')
 poolxml=next(p for p in ET.parse(source/'itempools.xml').getroot() if p.get('Name')=='goldenChest')
 eligible=[dict(e.attrib) for e in poolxml if e.get('Id') in ('32','255')]
 achievement=next(e for e in ET.parse(source/'achievements.xml').getroot() if e.get('id')=='139')
 assert item.get('cache')=='firedelay' and item.get('achievement')=='139' and [e['Id'] for e in eligible]==['32','255'] and all(e['Weight']=='1' for e in eligible)
 windows=[];md=H.capstone.Cs(H.capstone.CS_ARCH_X86,H.capstone.CS_MODE_32)
 for name,a,z in [('hanger-onion-counts',0x72f922,0x72fb7c),('screw-count',0x72fbcd,0x72fc21),('ordinary-curve',0x73006a,0x730143),('pool-rng',0x7015e9,0x701614),('weighted-scan',0x700c60,0x700e55)]:
  blob=pe.get_data(a-0x400000,z-a);save(name+'.asm',('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,a))+'\n').encode());windows.append(dict(name=name,start=hex(a),end=hex(z),sha256=hashlib.sha256(blob).hexdigest()))
 save('manifest.json',(json.dumps(dict(version='Repentance1.7.9b',executable_sha256=A.M.SHA,item=dict(item.attrib),achievement=dict(achievement.attrib),restricted_pool_entries=eligible,tear_cases=len(tears),pool_cases=len(choices),windows=windows,xml_sha256={x:hashlib.sha256((source/x).read_bytes()).hexdigest() for x in ('items.xml','itempools.xml','achievements.xml')},scope='Original inventory queries and combined Hanger/Onion +0.7-per-copy group plus Screw +0.5, then ordinary curve under supplied base and neutral multiplier. Original first numeric pool8 draw/weighted scan under supplied eligible32/255 entries; before profile/filter/depletion. Hanger requires achievement139 in preserved XML. DW availability is an explicit supported-content override, not native unlock progression. Full cache/callback/character/modifier/actor and pool/profile equivalence remain open.',full_native_acceptance=False),indent=2)+'\n').encode())
 print('PASS',len(tears),'native combined Tears cases /',len(choices),'two-entry gold-pool choices / pinned achievement139 metadata')
if __name__=='__main__':main()
