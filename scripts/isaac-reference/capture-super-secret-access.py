#!/usr/bin/env python3
"""Execute installed 1.7.9b super-secret-door admission; supplied door fields, empty inventory.
No door geometry, animations, floor generation or full actor claim.
"""
import csv,hashlib,importlib.util,json,struct
from pathlib import Path
import capstone,pefile
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_ECX
spec=importlib.util.spec_from_file_location('awards',Path(__file__).with_name('analyze-room-awards.py'))
A=importlib.util.module_from_spec(spec);spec.loader.exec_module(A)
raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
pe=pefile.PE(data=raw);f=A.NativeAwards(pe,raw);n=f.n;u=f.u;door=f.HEAP+0x300000
out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a28-super-secret/source';out.mkdir(parents=True,exist_ok=True)
f.write(f.GAME,1);f.write(f.ROOM+4,f.HEAP+0x310000);f.write(f.HEAP+0x310044,1)
rows=[]
for source,target in [(1,8),(8,1),(8,5),(5,8),(7,8),(8,7),(1,0),(1,2)]:
 for state in [0,1,2,3,7,8]:
  for substate in [0,2]:
   u.mem_write(door,bytes(0x400));f.write(door+8,state);f.write(door+12,substate);f.write(door+0x158,source);f.write(door+0x15c,target)
   sp=n.STACK+0xd000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,door);f.run(0x6dfe30)
   result=u.reg_read(UC_X86_REG_EAX)&255
   expected=int(substate!=2 and target!=0 and ((any(t in (7,8) for t in (source,target)) and 5 not in (source,target)) or state==3))
   assert result==expected,(source,target,state,substate,result,expected)
   rows.append([source,target,state,substate,result])
with (out/'native-admission.csv').open('w') as fp:
 w=csv.writer(fp,lineterminator='\n');w.writerow(['source_type','target_type','state','substate','can_blow_open']);w.writerows(rows)
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
for name,start,end in [('super-can-blow-open',0x6dfe30,0x6dff62),('super-try-blow-open',0x6e02b0,0x6e0a70)]:
 blob=pe.get_data(start-0x400000,end-start)
 (out/(name+'.asm')).write_text('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,start))+'\n')
(out/'manifest.json').write_text(json.dumps(dict(executable_sha256=A.M.SHA,native_cases=len(rows),entry='0x6dfe30',scope='Original complete CanBlowOpen helper with supplied ordinary room/door fields and empty inventory. TryBlowOpen preserved as static context only. Canyon blast geometry, gate rendering and optional-leaf allocation are adaptations. Special combat/miniboss/curse/ultra-secret overrides are not enabled.',full_native_acceptance=False),indent=2)+'\n')
print('PASS',len(rows),'native door admission cases')
