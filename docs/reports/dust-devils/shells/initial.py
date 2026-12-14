from pathlib import Path
from collections import defaultdict
import csv
import sys
source=Path(sys.argv[1])
out=Path(sys.argv[2])
seeds={}
tracks=[]
entries=defaultdict(list)
failures=[]
for f in source.glob("*.log"):
 for line in f.read_text().splitlines():
  if line.startswith("NEW\t"):
   _,s,floor,room,eid,ident,model,name=line.split("\t")
   entries[int(s)].append((int(floor),int(room),int(eid),ident,model,name))
  if line.startswith('TRACKS '):
   tracks.append(line.split()[1:])
  if line.startswith("FAIL "):
   failures.append(line)
  if line.startswith("SEED "):
   _,s,n,count=line.split()
   assert int(s) not in seeds
   seeds[int(s)]=(int(n),int(count))
print('Completed seeds',len(seeds),'failures',failures)
first=int(sys.argv[4]) if len(sys.argv)>4 else 1
assert not failures and set(seeds)==set(range(first,first+64))
total=sum(c for _,c in seeds.values())
floors=sum(n for n,_ in seeds.values())
groups=defaultdict(list)
for s in sorted(seeds):
 n,count=seeds[s]
 assert len(entries[s])==count
 assert set(range(1,n+1))=={row[0] for row in entries[s]}
 for d,r,id,ident,model,name in entries[s]:
  groups[ident,model,name].append((s,d,r,id))
fallback={k:v for k,v in groups.items() if k[1]=='procedural'}
print('Floors',floors,'initial placements',total,'procedural',sum(map(len,fallback.values())),'identities',len(fallback))
print('Additional procedural identities outside the supplied replays')
with open(sys.argv[3]) as inp:
 recorded={row['Identity'] for row in csv.DictReader(inp,delimiter='\t') if row['Native selection']=='procedural'}
extra={k[0] for k in fallback}-recorded
print(len(extra),sorted(extra))
print('Procedural identities only in recorded fights',sorted(recorded-{k[0] for k in fallback}))
with (out/'initial-roster.tsv').open('w',newline='') as fp:
 w=csv.writer(fp,delimiter='\t',lineterminator='\n')
 w.writerow(['Identity','Mechanics name','Selection','Count','First seed','Displayed floor','Displayed room','Entity'])
 for (ident,model,name),rows in sorted(groups.items(),key=lambda g:(g[0][1]!='procedural',-len(g[1]),g[0][0])):
  w.writerow([ident,name,model,len(rows),*min(rows)])
with (out/'initial-seeds.tsv').open('w',newline='') as fp:
 w=csv.writer(fp,delimiter='\t',lineterminator='\n')
 w.writerow(['Seed','Floors','Actors','Procedural'])
 for s,(n,count) in sorted(seeds.items()):
  w.writerow([s,n,count,sum(e[4]=='procedural' for e in entries[s])])
with (out/'initial-tracks.tsv').open('w',newline='') as fp:
 w=csv.writer(fp,delimiter='\t',lineterminator='\n')
 w.writerow(['Seed','Floor','Layout','All samples','Overlap beyond entrance','Centerline overlaps','Peak terrain Y','Farthest from entrance'])
 w.writerows(sorted(tracks,key=lambda row:(int(row[0]),int(row[1]))))
print('Rail yards',len(tracks),'with overlap past the entrance',sum(int(r[4])>0 for r in tracks))
