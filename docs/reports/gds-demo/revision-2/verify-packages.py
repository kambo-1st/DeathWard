from pathlib import Path
import zipfile,hashlib,json
root=Path(__file__).resolve().parents[4]
report=Path(__file__).resolve().parent
results={}
for platform in ['linux','windows']:
    package=root/'dist'/(f'roughshod-gds-{platform}-x64-20261210'+('-r2' if platform=='linux' else ''));archive=package.with_suffix('.zip')
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        if platform=='windows':
            target=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/gds-package-check-20261210')
            # This dedicated extraction folder belongs to this verification run.
            z.extractall(target)
    files=0
    for line in (package/'SHA256SUMS.txt').read_text().splitlines():
        expected,name=line.split('  ',1)
        assert hashlib.sha256((package/name).read_bytes()).hexdigest()==expected,name
        if platform=='windows':assert hashlib.sha256((target/package.name/name).read_bytes()).hexdigest()==expected,name
        files+=1
    results[platform]={'zip_crc':'pass','manifest':'pass','files':files,'archive_bytes':archive.stat().st_size}
    print(platform,results[platform],flush=True)
(report/'package-validation.json').write_text(json.dumps(results,indent=2)+'\n')
