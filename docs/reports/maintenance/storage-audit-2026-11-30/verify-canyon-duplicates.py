"""Read-only comparison against the preserved prototype; no extraction or deletion."""
from pathlib import Path
import hashlib,subprocess,tarfile,json,os
root=Path(__file__).resolve().parents[4];out=Path(__file__).resolve().parent
archive=root/'artifacts/canyon-prototype-2026-11-07.tar.zst'
# Read the committed checksum record rather than a copied literal.
expected=(root/'docs/artifacts/canyon-prototype-2026-11-07/canyon-prototype-2026-11-07.tar.zst.sha256').read_text().split()[0]
def digest(stream):
 h=hashlib.sha256()
 while chunk:=stream.read(1024*1024):h.update(chunk)
 return h.hexdigest()
with archive.open('rb') as f:actual=digest(f)
assert actual==expected,'Archive checksum mismatch'
tracked={os.fsdecode(p) for p in subprocess.check_output(['git','ls-files','-z','--','docs/reports/cliff-formations'],cwd=root).split(b'\0') if p}
local={str(p.relative_to(root)):p for p in (root/'docs/reports/cliff-formations').rglob('*') if p.is_file() and not p.is_symlink()}
prefix='canyon-prototype-2026-11-07/source/'
matched=[];different=[];seen=set()
process=subprocess.Popen(['zstd','-dc',str(archive)],stdout=subprocess.PIPE)
with tarfile.open(fileobj=process.stdout,mode='r|') as tar:
 for member in tar:
  if not member.isfile() or not member.name.startswith(prefix):continue
  name=member.name[len(prefix):]
  if name not in local:continue
  seen.add(name);path=local[name];st=path.stat()
  if member.size!=st.st_size:different.append(name);continue
  with path.open('rb') as f:local_hash=digest(f)
  if digest(tar.extractfile(member))!=local_hash:different.append(name);continue
  matched.append({'path':name,'sha256':local_hash,'bytes':st.st_size,'allocated_bytes':st.st_blocks*512,'hardlinks':st.st_nlink,'tracked':name in tracked})
assert process.wait()==0
candidates=[item for item in matched if not item['tracked'] and item['hardlinks']==1]
result={'archive':str(archive.relative_to(root)),'archive_sha256':actual,'matched_files':len(matched),'mismatches':different,'not_in_archive':sorted(set(local)-seen),'tracked_files_preserved':len(tracked),'untracked_duplicate_files':len(candidates),'candidate_allocated_bytes':sum(p['allocated_bytes'] for p in candidates),'deleted':False,'candidates':candidates}
(out/'canyon-duplicates.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k!='candidates'},indent=2))
