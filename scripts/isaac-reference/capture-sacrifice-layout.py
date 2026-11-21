#!/usr/bin/env python3
"""Pin recorded13.7.0 slots and native singleton RNG progression; no native floor-selection claim."""
import argparse,csv,hashlib,importlib.util,io,json,re,struct
from pathlib import Path
import pefile
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP

def module(name,file):
 spec=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
A=module('awards','analyze-room-awards.py');F=module('floor','audit-live-floor.py')
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--check',action='store_true');args=ap.parse_args()
 out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a33-sacrifice-surroundings/source';out.mkdir(parents=True,exist_ok=True)
 def save(name,raw):
  if args.check:assert (out/name).read_bytes()==raw,name
  else:(out/name).write_bytes(raw)
 rooms,stb=F.read_stb(F.SOURCE/'rooms/00.special rooms.stb');room=next(r for r in rooms if (r['type'],r['variant'],r['subtype'])==(13,7,0));assert len(room['slots'])==9
 expected=[]
 for ordinal,slot in enumerate(room['slots']):
  assert len(slot['choices'])==1
  v=slot['choices'][0];expected.append((ordinal,slot['x'],slot['y'],v['type'],v['variant'],v['subtype']))
 header=(A.M.ROOT/'src/world/SourceSacrificeRoom.hpp').read_text();actual=[tuple(map(int,g)) for g in re.findall(r'\{(\d+),(\d+),(\d+),(\d+),(\d+),(\d+)\}',header)]
 assert actual==expected,'C++ slot metadata differs from installed STB'
 save('room.json',(json.dumps(room,indent=2)+'\n').encode())
 raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA;f=A.NativeAwards(pefile.PE(data=raw),raw);u=f.u;n=f.n;rows=[]
 for seed in [2731255046]+[((i+1)*0x9e3779b9)&0xffffffff for i in range(128)]:
  rng=n.STACK+0x1000;u.mem_write(rng,struct.pack('<4I',seed,2,7,7))
  for ordinal,x,y,t,v,s in expected:
   sp=n.STACK+0x9000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,rng);f.run(0x7a7e20)
   rows.append((seed,ordinal,f.integer(rng),x,y,t,v,s))
 buf=io.StringIO();w=csv.writer(buf,lineterminator='\n');w.writerow(['spawn_seed','ordinal','seed','x','y','type','variant','subtype']);w.writerows(rows);save('native-slots.csv',buf.getvalue().encode())
 manifest={'executable_sha256':A.M.SHA,'native_slot_cases':len(rows),'metadata_slots':len(expected),'enabled_ordinals':[3,4,5],'deferred_ordinals':[0,1,2,6,7,8],'web_evidence':'../../d14a27-secret-contents/source/manifest.json','scope':'Original STB coordinates/order and native singleton RNG steps; central spike retains accepted D32 seed adapter. D33 enables ordinary rock and web only. Native floor selection, grid initialization/seed wrapper and all remaining props are not claimed.'}
 save('manifest.json',(json.dumps(manifest,indent=2)+'\n').encode());print('PASS9 STB slots,',len(rows),'native singleton steps; six surrounding slots remain deferred')
if __name__=='__main__':main()
