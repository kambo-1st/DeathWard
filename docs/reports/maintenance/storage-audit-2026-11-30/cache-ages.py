"""Inventory cache metadata only; timestamps show changes, not reliable last use."""
from pathlib import Path
from datetime import datetime,timezone
from zoneinfo import ZoneInfo
import os,stat,json,collections
HERE=Path(__file__).resolve().parent
now=datetime.now(timezone.utc);tz=ZoneInfo('Europe/Berlin')
def stamp(t):return datetime.fromtimestamp(t,tz).isoformat(timespec='seconds')
def inventory(root):
 buckets=collections.Counter();mbuckets=collections.Counter();files=0;total=0;times=[];changes=[];access=[];errors=[];seen=set()
 for base,dirs,names in os.walk(root,followlinks=False):
  dirs[:]=[d for d in dirs if not (Path(base)/d).is_symlink()]
  for name in names:
   p=Path(base)/name
   try:s=p.lstat()
   except OSError as e:errors.append(str(p)+': '+str(e));continue
   if not stat.S_ISREG(s.st_mode) or (s.st_dev,s.st_ino) in seen:continue
   seen.add((s.st_dev,s.st_ino));size=s.st_blocks*512;total+=size;files+=1
   times.append(s.st_mtime);changes.append(s.st_ctime);access.append(s.st_atime)
   for timestamp,dest in [(s.st_ctime,buckets),(s.st_mtime,mbuckets)]:
    age=(now.timestamp()-timestamp)/86400
    band='future' if age<0 else '<7d' if age<7 else '7-30d' if age<30 else '30-90d' if age<90 else '90-180d' if age<180 else '>=180d'
    dest[band]+=size
 return {'path':str(root),'regular_files':files,'allocated_bytes':total,'oldest_modified':stamp(min(times)) if times else None,'newest_modified':stamp(max(times)) if times else None,'oldest_local_change':stamp(min(changes)) if changes else None,'newest_local_change':stamp(max(changes)) if changes else None,'bytes_by_local_change_age':dict(buckets),'bytes_by_modified_age':dict(mbuckets),'errors':errors}
roots=[Path('/home/kambo/.cache')/name for name in ['pip','ms-playwright','puppeteer','yarn','node-gyp','composer','uv','electron','rubocop_cache']]
results=[inventory(p) for p in roots if p.is_dir()]
browser=[]
for base in [Path('/home/kambo/.cache/ms-playwright'),Path('/home/kambo/.cache/puppeteer'),Path('/home/kambo/.cache/electron')]:
 if base.exists():
  for p in sorted(base.iterdir()):
   if p.is_dir() and not p.is_symlink() and not p.name.startswith('.'):browser.append(inventory(p))
report={'observed_at':now.astimezone(tz).isoformat(timespec='seconds'),'basis':'Regular-file mtime and ctime; ctime is local inode change, not creation or reliable last use. Access times are not used to assert inactivity. Bundled browser mtimes can predate installation.','deleted':False,'caches':results,'browser_subdirectories':browser}
(HERE/'cache-ages.json').write_text(json.dumps(report,indent=2)+'\n')
for item in results:
 print(json.dumps({'cache':Path(item['path']).name,'GiB':round(item['allocated_bytes']/2**30,3),'oldest_local_change':item['oldest_local_change'],'newest_local_change':item['newest_local_change'],'age_GiB':{k:round(v/2**30,3) for k,v in item['bytes_by_local_change_age'].items()}}))
