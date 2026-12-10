from pathlib import Path
import hashlib,json,zipfile,subprocess
r=Path(__file__).resolve().parent
root=r.parents[3]
def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
    return h.hexdigest()
results={};assets={}
for platform in ('linux','windows'):
    record=json.loads((r/f'{platform}-package.json').read_text())
    package=Path(record['package']);archive=Path(record['archive'])
    assert sha(archive)==record['sha256']
    assert archive.with_suffix('.zip.sha256').read_text().split()[0]==record['sha256']
    manifest={name:digest for digest,name in (line.split('  ',1) for line in (package/'SHA256SUMS.txt').read_text().splitlines())}
    for name,digest in manifest.items():assert sha(package/name)==digest,name
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        expected={str(Path(package.name)/name) for name in manifest}|{package.name+'/SHA256SUMS.txt'}
        assert set(z.namelist())==expected
        for name,digest in manifest.items():
            with z.open(str(Path(package.name)/name)) as f:
                h=hashlib.sha256()
                for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
            assert h.hexdigest()==digest,name
        if platform=='linux':
            for name in ('Play Roughshod.sh','game/deathward'):
                assert (z.getinfo(package.name+'/'+name).external_attr>>16)&0o111,name
    build=json.loads((package/'BUILD.json').read_text())
    assert not build['working_tree_build']
    for name,digest in build['source_sha256'].items():assert sha(root/name)==digest,name
    assert build['seed']==72 and build['enemy_copies']==4
    assert (package/'game/assets/gds/attract.cfg').read_text().strip()=='ROUGHSHOD_ATTRACT 1 60'
    runtime=root/'build/deathward' if platform=='linux' else Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/gds-build/cmake/Release/deathward.exe')
    executable=package/'game'/runtime.name
    assert sha(runtime)==sha(executable)
    assets[platform]={p.relative_to(package/'game/assets').as_posix():sha(p) for p in (package/'game/assets').rglob('*') if p.is_file()}
    r9=root/'dist'/f'roughshod-gds-{platform}-x64-20261210-r9'/'game/assets'
    previous={p.relative_to(r9).as_posix():sha(p) for p in r9.rglob('*') if p.is_file()}
    assert previous==assets[platform],'Changed accepted runtime assets'
    results[platform]={'archive':str(archive),'bytes':archive.stat().st_size,'sha256':record['sha256'],'source_commit':build['base_commit'],'source_clean':True,'files':len(manifest)+1,'crc':'pass','manifest_and_zip_contents':'pass','packaged_executable_matches_checked_runtime':True,'assets_unchanged_from_r9':True,'executable_sha256':sha(executable)}
assert assets['linux']==assets['windows']
results['asset_parity']={'identical':True,'files':len(assets['linux'])}
protected=json.loads((root/'docs/reports/gds-demo/protected-before.json').read_text())
changed=[name for name,digest in protected.items() if not Path(name).is_file() or sha(Path(name))!=digest]
assert not changed,changed
results['protected_inputs']={'checked':len(protected),'changed':changed}
(r/'package-validation.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results,indent=2),flush=True)
