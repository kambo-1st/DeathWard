from pathlib import Path
import hashlib,json,zipfile
r=Path(__file__).resolve().parent
p=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/gds-packages/roughshod-gds-windows-x64-20261210-r9')
a=p.with_suffix('.zip')
for line in (p/'SHA256SUMS.txt').read_text().splitlines():
    expected,name=line.split('  ',1)
    assert hashlib.sha256((p/name).read_bytes()).hexdigest()==expected,name
if a.exists():a.rename(a.with_suffix('.zip.interrupted'))
with zipfile.ZipFile(a,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for f in sorted(p.rglob('*')):
        if f.is_file():z.write(f,(Path(p.name)/f.relative_to(p)).as_posix())
with zipfile.ZipFile(a) as z:assert z.testzip() is None
h=hashlib.sha256(a.read_bytes()).hexdigest()
a.with_suffix('.zip.sha256').write_text(f'{h}  {a.name}\n')
(r/'windows-package.json').write_text(json.dumps({'package':str(p),'archive':str(a),'bytes':a.stat().st_size,'sha256':h})+'\n')
print('Windows ZIP completed and verified',flush=True)
