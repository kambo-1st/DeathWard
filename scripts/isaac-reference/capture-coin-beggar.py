#!/usr/bin/env python3
"""Bounded installed6.4 payment/counter/reward instructions; world endpoints hosted."""
import csv,hashlib,importlib.util,json,struct
from pathlib import Path
import pefile,capstone
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
spec=importlib.util.spec_from_file_location('awards',Path(__file__).with_name('analyze-room-awards.py'));A=importlib.util.module_from_spec(spec);spec.loader.exec_module(A)
raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
pe=pefile.PE(data=raw);f=A.NativeAwards(pe,raw);u=f.u;n=f.n;b=n.ebp;actor=f.HEAP+0x10000;rng=actor+0x334
out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a30-coin-beggar/source';out.mkdir(parents=True,exist_ok=True)
stops={0x63ece7,0x63f171,0x63e3fe,0x63ea6a,0x63ee90,0x63e848,0x63f5c5};spawned=[];pool=[];payments=[]
def host(u,at,size,data):
 if at in stops:u.emu_stop();return
 # Only cosmetic throwing/placement code uses this independent temporary RNG.
 if at in (0x63be6f,0x63c077):
  u.reg_write(UC_X86_REG_EIP,0x63bf46 if at==0x63be6f else 0x63c146);return
 sp=u.reg_read(UC_X86_REG_ESP);ret=f.integer(sp);value=0;cleanup=0
 if at==0x73af30 or at==0x73b950:cleanup=8 # No Bumbo/Maggy's Faith in supported profile.
 elif at==0x725740:payments.append(struct.unpack('<i',u.mem_read(sp+4,4))[0]);cleanup=4
 elif at==0x412740:cleanup=4;value=f.GAME+0x300000
 elif at in (0x5ef580,0x639050):pass # No alternate room-pool overrides.
 elif at==0x427900:value=f.ITEMS+0x10000;cleanup=4
 elif at==0x701230:pool.append(f.integer(sp+4));value=25;cleanup=12 # Supplied pool10 result; selection is separate.
 elif at==0x640f60:value=f.integer(sp+4);u.mem_write(value,struct.pack('<2f',0,0));cleanup=4
 elif at==0x422e20:spawned.append(struct.unpack('<7I',u.mem_read(sp+4,28)));value=actor+0x1000;cleanup=28
 elif at==0x4054f0:cleanup=8
 elif at==0x420330:cleanup=8;value=f.GAME+0x300000
 elif at==0x55dc20:pass
 else:raise RuntimeError(hex(at))
 u.reg_write(UC_X86_REG_EAX,value);u.reg_write(UC_X86_REG_ESP,sp+4+cleanup);u.reg_write(UC_X86_REG_EIP,ret)
for addr in stops|{0x63be6f,0x63c077,0x73af30,0x73b950,0x725740,0x412740,0x5ef580,0x639050,0x427900,0x701230,0x640f60,0x422e20,0x4054f0,0x420330,0x55dc20}:u.hook_add(UC_HOOK_CODE,host,begin=addr,end=addr)
def setup(seed):
 u.reg_write(UC_X86_REG_EBP,b);u.reg_write(UC_X86_REG_ESP,b-0x2000);u.reg_write(UC_X86_REG_EDI,actor);u.reg_write(UC_X86_REG_EBX,rng);u.reg_write(UC_X86_REG_ESI,n.PLAYER)
 u.mem_write(rng,struct.pack('<4I',seed,1,11,6));f.write(actor+0x2c,4);f.write(actor+0x360,2);f.write(b-0xb8,actor);f.write(b-0xa0,n.PLAYER);f.write(b-0x8c,actor+0x2000)
 spawned.clear();pool.clear();payments.clear()
def save(name,headers,rows):
 with (out/name).open('w') as fp:w=csv.writer(fp,lineterminator='\n');w.writerow(headers);w.writerows(rows)
seeds=[((i+1)*0x9e3779b9)&0xffffffff for i in range(512)]+[1,20,42,12345,0xffffffff]
rows=[]
for seed in seeds:
 for count in [0,1,2,3,4,6,8]:
  setup(seed);f.write(actor+0x36c,count);u.reg_write(UC_X86_REG_EBX,n.PLAYER)
  u.emu_start(0x63f0a5,0x63f171,count=10000);end=u.reg_read(UC_X86_REG_EIP);assert end in [0x63ece7,0x63f171]
  rows.append([seed,count,int(end==0x63ece7),f.integer(actor+0x36c),f.integer(rng)])
save('native-donations.csv',['seed','counter_before','pay_prize','counter_after','seed_after'],rows)
rewards=[]
for seed in seeds:
 setup(seed);u.emu_start(0x63be5e,0x63e3fe,count=100000);assert u.reg_read(UC_X86_REG_EIP)==0x63e3fe and len(spawned)==1
 v=spawned[0];assert v[0]==5 and v[1] in [10,30,40,100,300]
 rewards.append([seed,v[1],v[5],v[6],int(f.integer(actor+0x360)==4),pool[0] if pool else 0,f.integer(rng)])
save('native-rewards.csv',['seed','variant','subtype','pickup_seed','leaves','pool_seed','seed_after'],rewards)
gates=[]
for state in [0,1,2,3,4]:
 for cooldown in [0,1,8]:
  setup(1);f.write(actor+0x360,state);u.mem_write(actor+0x36a,struct.pack('<H',cooldown));f.write(n.PLAYER+0x28,1);u.reg_write(UC_X86_REG_EBX,n.PLAYER)
  u.emu_start(0x63e7cd,0x63e848,count=10000);gates.append([state,cooldown,int(u.reg_read(UC_X86_REG_EIP)==0x63e848)])
save('native-contact.csv',['state','cooldown','allowed'],gates)
payment=[]
for coins in [0,1,2,7,99]:
 setup(1);u.reg_write(UC_X86_REG_EBX,n.PLAYER);f.write(n.PLAYER+0x12b8,coins);u.emu_start(0x63e8de,0x63ea6a,count=10000);payment.append([coins,payments[0] if payments else 0])
save('native-payment.csv',['coins','delta'],payment)
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);windows=[]
for name,start,end in [('counter',0x63f0a5,0x63f180),('payout',0x63be16,0x63c1e0),('contact',0x63e7cd,0x63e8f2),('animation-state',0x63ece7,0x63ed1e),('departure',0x63e5fb,0x63e643)]:
 blob=pe.get_data(start-0x400000,end-start);(out/(name+'.asm')).write_text('\n'.join(f'{i.address:08x} {i.mnemonic} {i.op_str}'.rstrip() for i in md.disasm(blob,start))+'\n');windows.append(dict(name=name,start=hex(start),end=hex(end),sha256=hashlib.sha256(blob).hexdigest()))
manifest=dict(executable_sha256=A.M.SHA,donation_cases=len(rows),reward_cases=len(rewards),contact_cases=len(gates),payment_cases=len(payment),windows=windows,scope='Normal6.4, no Bumbo/Maggys Faith/alternate pool overrides. Original RNG/counter/category/food/prize-seed/departure decisions. Animation/physical contact, throwing placement, collectible pool10 result, factory/profile endpoints hosted. Source values remain separate from supported DW reward adapters.',full_native_acceptance=False)
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print('PASS',manifest)
