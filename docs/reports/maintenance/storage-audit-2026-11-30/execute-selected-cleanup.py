"""Remove only the user's selected, previously audited scopes after revalidation."""
from pathlib import Path,PurePosixPath
import os,stat,subprocess,hashlib,json,shutil,sys,collections
from datetime import datetime,timezone
ROOT=Path(__file__).resolve().parents[4];HERE=Path(__file__).resolve().parent
assert ROOT==Path('/home/kambo/workspace/DeathWard') and '--apply' in sys.argv
assert not (HERE/'selected-cleanup-result.json').exists(),'Cleanup already has a result; inspect before rerunning.'
assert shutil.rmtree.avoids_symlink_attacks
manifest=json.loads((HERE/'canyon-duplicates.json').read_text())
plan=json.loads((HERE/'cleanup-plan.json').read_text())
files=manifest['candidates'];directories=[x['path'] for x in plan['phase2']['obsolete_trailer_intermediates']]
assert len(files)==5219 and len(directories)==9
assert set(directories)=={'artifacts/trailer-'+n for n in ['action-cut','dynamic-cut','first-cut','fort-scenes-v2','fort-cut','scene-cut','sync-cut','vegetation-350','weather-cut']}

def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  while chunk:=f.read(1024*1024):h.update(chunk)
 return h.hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
def checked_path(name):
 parts=PurePosixPath(name).parts
 assert parts and not PurePosixPath(name).is_absolute() and '..' not in parts,name
 p=ROOT
 for part in parts:
  p=p/part;assert not p.is_symlink(),str(p)
 assert p.resolve().is_relative_to(ROOT),name
 return p
tracked={os.fsdecode(p) for p in git('ls-files','-z').split(b'\0') if p}
for d in directories:assert not any(p==d or p.startswith(d+'/') for p in tracked),d
protected=[ROOT/manifest['archive'],ROOT/'artifacts/deathward-push-repair-20261107T182441Z/original-history.bundle',Path('/home/kambo/.local/share/deathward/reviews/first-floor-d02/campaign.save.balance/export.json'),Path('/home/kambo/.local/share/deathward/visual.cfg')]
protected_hashes={str(p):sha(p) for p in protected}
assert protected_hashes[str(protected[0])]==manifest['archive_sha256']
assert protected_hashes[str(protected[1])]==(protected[1].parent/'original-history.bundle.sha256').read_text().split()[0]
trailer_check=subprocess.check_output([sys.executable,'trailer/fort-scenes-v2/verify_archive.py'],cwd=ROOT,text=True).strip()
head=git('rev-parse','HEAD').decode().strip();diff_hash=hashlib.sha256(git('diff','--binary','HEAD')).hexdigest();index_hash=sha(ROOT/'.git/index')
print('Preserved archive hashes and accepted editable trailer verified.',flush=True)
identities={};allocated_by_inode={};count_by_inode=collections.Counter();directory_bytes=0

def note(path,s):
 key=(s.st_dev,s.st_ino);allocated_by_inode[key]=(s.st_blocks*512,s.st_nlink);count_by_inode[key]+=1
for item in files:
 name=item['path'];assert name.startswith('docs/reports/cliff-formations/') and name not in tracked,name
 p=checked_path(name);s=p.lstat()
 assert stat.S_ISREG(s.st_mode) and s.st_nlink==1 and s.st_size==item['bytes'],name
 assert sha(p)==item['sha256'],name
 identities[name]=(s.st_dev,s.st_ino,s.st_size,s.st_mtime_ns,s.st_ctime_ns);note(p,s)
for name in directories:
 p=checked_path(name);assert p.is_dir(),name
 for base,dirs,names in os.walk(p,followlinks=False):
  directory_bytes+=Path(base).lstat().st_blocks*512
  for n in names:
   f=Path(base)/n;s=f.lstat();assert stat.S_ISREG(s.st_mode) or stat.S_ISLNK(s.st_mode),str(f);note(f,s)
print('All 5,219 exact duplicate files rehashed; nine untracked trailer directories checked.',flush=True)
exact={str(ROOT/x['path']) for x in files};prefixes=tuple(str(ROOT/d)+'/' for d in directories);dirset={str(ROOT/d) for d in directories}
def target(path):
 path=path.removesuffix(' (deleted)')
 return path in exact or path in dirset or path.startswith(prefixes)
active=[];unreadable=set()
for proc in Path('/proc').iterdir():
 if not proc.name.isdigit() or int(proc.name)==os.getpid():continue
 try:
  for link in [proc/'cwd',proc/'exe',*(proc/'fd').iterdir()]:
   try:
    value=os.readlink(link)
    if target(value):active.append({'pid':int(proc.name),'reference':value})
   except (FileNotFoundError,PermissionError,OSError):pass
  try:
   for line in (proc/'maps').read_text().splitlines():
    fields=line.split(None,5)
    if len(fields)==6 and target(fields[5]):active.append({'pid':int(proc.name),'reference':fields[5]})
  except (FileNotFoundError,PermissionError):pass
  try:
   for arg in (proc/'cmdline').read_bytes().split(b'\0'):
    value=os.fsdecode(arg)
    if value.startswith('/') and target(value):active.append({'pid':int(proc.name),'reference':value})
  except (FileNotFoundError,PermissionError):pass
 except FileNotFoundError:pass
 except PermissionError:unreadable.add(int(proc.name))
assert not active,active
# Recheck every ancestor and inode immediately before the deletion pass.
for name,identity in identities.items():
 s=checked_path(name).lstat();assert identity==(s.st_dev,s.st_ino,s.st_size,s.st_mtime_ns,s.st_ctime_ns),name
for name in directories:checked_path(name)
pre=shutil.disk_usage(ROOT)
record={'authorized_scopes':['verified canyon duplicates','old trailer intermediates'],'started_at':datetime.now(timezone.utc).isoformat(),'head':head,'tracked_diff_sha256':diff_hash,'index_sha256':index_hash,'protected_hashes':protected_hashes,'trailer_before':trailer_check,'active_target_references':active,'unreadable_processes':sorted(unreadable),'canyon_files':len(files),'trailer_directories':directories,'expected_released_allocated_bytes':sum(size for key,(size,links) in allocated_by_inode.items() if count_by_inode[key]>=links)+directory_bytes,'external_hardlinks':sum(1 for key,(_,links) in allocated_by_inode.items() if count_by_inode[key]<links),'free_before_bytes':pre.free,'free_available_before_bytes':os.statvfs(ROOT).f_bavail*os.statvfs(ROOT).f_frsize,'deletion_started':False}
(HERE/'selected-cleanup-preflight.json').write_text(json.dumps(record,indent=2)+'\n')
print('No active references found; deleting only the two authorized scopes.',flush=True)
with (HERE/'selected-cleanup-deletions.jsonl').open('x') as log:
 for item in files:
  p=checked_path(item['path']);s=p.lstat();assert identities[item['path']]==(s.st_dev,s.st_ino,s.st_size,s.st_mtime_ns,s.st_ctime_ns)
  fd=os.open(p.parent,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
  try:os.unlink(p.name,dir_fd=fd)
  finally:os.close(fd)
  log.write(json.dumps({'file':item['path']})+'\n')
 log.flush()
 for name in directories:
  p=checked_path(name);shutil.rmtree(p)
  log.write(json.dumps({'directory':name})+'\n');log.flush()
# Empty canyon directories are harmless; leave them to keep this operation file-exact.
assert not any((ROOT/x['path']).exists() for x in files)
assert not any((ROOT/d).exists() for d in directories)
assert git('rev-parse','HEAD').decode().strip()==head
assert hashlib.sha256(git('diff','--binary','HEAD')).hexdigest()==diff_hash
assert sha(ROOT/'.git/index')==index_hash
for name,digest in protected_hashes.items():assert sha(Path(name))==digest,name
trailer_after=subprocess.check_output([sys.executable,'trailer/fort-scenes-v2/verify_archive.py'],cwd=ROOT,text=True).strip()
record.update({'completed_at':datetime.now(timezone.utc).isoformat(),'deletion_started':True,'deleted':True,'free_after_bytes':shutil.disk_usage(ROOT).free,'free_available_after_bytes':os.statvfs(ROOT).f_bavail*os.statvfs(ROOT).f_frsize,'trailer_after':trailer_after,'protected_hashes_after':'identical','tracked_diff_after':'identical','index_after':'identical','caches_deleted':False})
(HERE/'selected-cleanup-result.json').write_text(json.dumps(record,indent=2)+'\n')
print(json.dumps({'deleted_canyon_files':len(files),'deleted_trailer_directories':len(directories),'removed_allocated_GiB':round(record['expected_released_allocated_bytes']/2**30,3),'available_before_GiB':round(record['free_available_before_bytes']/2**30,3),'available_after_GiB':round(record['free_available_after_bytes']/2**30,3),'preserved':'hashes, HEAD, index, tracked changes and accepted trailer verified'},indent=2),flush=True)
