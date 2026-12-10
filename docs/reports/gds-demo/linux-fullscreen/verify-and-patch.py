from pathlib import Path
import hashlib,json,zipfile,subprocess
root=Path(__file__).resolve().parents[4]
r=Path(__file__).resolve().parent
record=json.loads((r/'package.json').read_text())
p=Path(record['package']);archive=Path(record['archive'])
old=p.parent/'roughshod-gds-linux-x64-20261210-final'
def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
    return h.hexdigest()
manifest={name:h for h,name in (line.split('  ',1) for line in (p/'SHA256SUMS.txt').read_text().splitlines())}
assert sha(archive)==record['sha256']
for name,h in manifest.items():assert sha(p/name)==h,name
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    assert set(z.namelist())=={p.name+'/'+name for name in manifest}|{p.name+'/SHA256SUMS.txt'}
    for name,h in manifest.items():assert hashlib.sha256(z.read(p.name+'/'+name)).hexdigest()==h,name
    assert (z.getinfo(p.name+'/game/deathward').external_attr>>16)&0o111
build=json.loads((p/'BUILD.json').read_text())
assert not build['working_tree_build']
for name,h in build['source_sha256'].items():assert sha(root/name)==h,name
assets={q.relative_to(p/'game/assets').as_posix():sha(q) for q in (p/'game/assets').rglob('*') if q.is_file()}
oldassets={q.relative_to(old/'game/assets').as_posix():sha(q) for q in (old/'game/assets').rglob('*') if q.is_file()}
assert assets==oldassets
patch=p.parent/'roughshod-linux-fullscreen-update-20261210.zip'
assert not patch.exists(), 'Preserve existing patch'
changed=[name for name in manifest if not (old/name).is_file() or sha(old/name)!=manifest[name]]+['SHA256SUMS.txt']
assert set(changed)=={'game/deathward','BUILD.json','READ ME.txt','SHA256SUMS.txt'},changed
with zipfile.ZipFile(patch,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for name in changed:z.write(p/name,name)
with zipfile.ZipFile(patch) as z:
    assert z.testzip() is None
    # Verify a logical overlay onto the previously shipped stock package.
    for name,h in manifest.items():
        data=z.read(name) if name in changed else (old/name).read_bytes()
        assert hashlib.sha256(data).hexdigest()==h,name
patch.with_suffix('.zip.sha256').write_text(f'{sha(patch)}  {patch.name}\n')
protected=json.loads((root/'docs/reports/gds-demo/protected-before.json').read_text())
for name,h in protected.items():assert sha(Path(name))==h,name
windows=json.loads((root/'docs/reports/gds-demo/final-20261210/windows-package.json').read_text())
assert sha(Path(windows['archive']))==windows['sha256']
results={'package':record,'source_commit':build['base_commit'],'source_clean':True,'crc_and_manifests':'pass','runtime_assets_unchanged':len(assets),'protected_inputs_unchanged':len(protected),'windows_final_unchanged':True,'patch':{'archive':str(patch),'bytes':patch.stat().st_size,'sha256':sha(patch),'files':changed,'overlay_on_previous_final':'pass'}}
(r/'verification.json').write_text(json.dumps(results,indent=2)+'\n')
for target in (p,archive,archive.with_suffix('.zip.sha256'),patch,patch.with_suffix('.zip.sha256')):
    link=root/'dist'/target.name
    if link.is_symlink():assert link.resolve()==target.resolve()
    else:
        assert not link.exists()
        link.symlink_to(target,target_is_directory=target.is_dir())
print(json.dumps(results,indent=2),flush=True)
