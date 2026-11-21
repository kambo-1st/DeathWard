#!/usr/bin/env python3
"""Execute native pickup resolution for ordinary versus sacrifice-room context."""
import importlib.util,pefile,csv
s=importlib.util.spec_from_file_location('a',str(__import__('pathlib').Path(__file__).with_name('analyze-room-awards.py')));a=importlib.util.module_from_spec(s);s.loader.exec_module(a);raw=a.M.EXE.read_bytes();f=a.NativeAwards(pefile.PE(data=raw),raw)
rows=[]
for v in (10,20,40):
 for i in range(1,129):
  seed=(i*0x9e3779b9)&0xffffffff
  f.write(f.ROOM+8,1);one=f.pickup(seed,v)
  f.write(f.ROOM+8,13);thirteen=f.pickup(seed,v)
  assert one==thirteen,(seed,v,one,thirteen)
  rows.append((seed,v,*thirteen))
p=a.M.ROOT/'docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/source/sacrifice-pickups.csv'
with p.open('w') as out:
 w=csv.writer(out,lineterminator='\n');w.writerow(['seed','variant','result_variant','subtype']);w.writerows(rows)
print('PASS384 native ordinary/sacrifice-context pickup comparisons')
