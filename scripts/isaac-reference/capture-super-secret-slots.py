#!/usr/bin/env python3
"""Pin8.14.20 and execute its two singleton slot RNG steps. Factory/AI not claimed."""
from pathlib import Path
import importlib.util,hashlib,json,struct,csv
import pefile
from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_ECX

def module(name,file):
 s=importlib.util.spec_from_file_location(name,Path(__file__).with_name(file));m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
A=module('awards','analyze-room-awards.py');F=module('floor','audit-live-floor.py')
out=A.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a28-super-secret/source';out.mkdir(parents=True,exist_ok=True)
rooms,stb=F.read_stb(F.SOURCE/'rooms/00.special rooms.stb');room=next(r for r in rooms if (r['type'],r['variant'],r['subtype'])==(8,14,20))
assert len(room['slots'])==2
assert [(s['x'],s['y'],s['choices'][0]['type'],s['choices'][0]['variant'],s['choices'][0]['subtype']) for s in room['slots']]==[(4,3,6,4,0),(8,3,6,2,0)]
(out/'room.json').write_text(json.dumps(room,indent=2)+'\n')
raw=A.M.EXE.read_bytes();assert hashlib.sha256(raw).hexdigest()==A.M.SHA
f=A.NativeAwards(pefile.PE(data=raw),raw);n=f.n;u=f.u;rows=[]
for seed in [2681287266]+[((i+1)*0x9e3779b9)&0xffffffff for i in range(128)]:
 rng=n.STACK+0x1000;u.mem_write(rng,struct.pack('<4I',seed,2,7,7))
 for ordinal,slot in enumerate(room['slots']):
  sp=n.STACK+0x9000;f.write(sp,n.STOP);u.reg_write(UC_X86_REG_ESP,sp);u.reg_write(UC_X86_REG_ECX,rng);f.run(0x7a7e20)
  c=slot['choices'][0];assert len(slot['choices'])==1
  rows.append([seed,ordinal,f.integer(rng),slot['x'],slot['y'],c['type'],c['variant'],c['subtype']])
with (out/'native-slots.csv').open('w') as fp:
 w=csv.writer(fp,lineterminator='\n');w.writerow(['spawn_seed','ordinal','seed','x','y','type','variant','subtype']);w.writerows(rows)
import xml.etree.ElementTree as ET
xml=F.SOURCE/'entities2.xml'
if not xml.exists():
 xml=next((A.M.ROOT/'reference/isaac-repentance-1.7.9b/extracted').rglob('entities2.xml'))
entities=[dict(e.attrib) for e in ET.parse(xml).getroot() if e.attrib.get('id')=='6' and e.attrib.get('variant') in ('2','4') and e.attrib.get('subtype','0')=='0']
assert len(entities)==2
(out/'entities.json').write_text(json.dumps(dict(path=str(xml.relative_to(A.M.ROOT)),sha256=hashlib.sha256(xml.read_bytes()).hexdigest(),entities=entities),indent=2)+'\n')
(out/'slot-manifest.json').write_text(json.dumps(dict(executable_sha256=A.M.SHA,stb=stb,native_cases=len(rows),captured_spawn_seed=2681287266,scope='Two singleton slot RNG steps in original order. Ordinal0 beggar remains unsupported; ordinal1 blood machine reuses bounded D14a.9/.12 behavior. DW descriptor seed and direct machine initialization are adapters; source floor allocation, full factory and beggar are not claimed.',full_native_acceptance=False),indent=2)+'\n')
print('PASS',len(rows),'native source slot steps; pinned beggar and blood-machine identities')
