from pathlib import Path
import subprocess,json,zipfile,hashlib
r=Path(__file__).resolve().parent;root=r.parents[3];results={}
for platform,runtime in [('linux',root/'build'),('windows',Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/gds-build/cmake/Release'))]:
    package=root/'dist'/f'roughshod-gds-{platform}-x64-20261210-r5'
    result=subprocess.run(['python3',str(root/'scripts/package-gds-demo.py'),'--runtime',str(runtime),'--platform',platform,'--output',str(package)],cwd=root,capture_output=True,text=True)
    (r/(platform+'-package.json')).write_text(result.stdout)
    if result.returncode:raise RuntimeError(result.stderr)
    archive=package.with_suffix('.zip')
    with zipfile.ZipFile(archive) as z:assert z.testzip() is None
    files=0
    for line in (package/'SHA256SUMS.txt').read_text().splitlines():
        expected,name=line.split('  ',1);assert hashlib.sha256((package/name).read_bytes()).hexdigest()==expected;files+=1
    results[platform]={'crc':'pass','manifest':'pass','files':files}
    print(platform,results[platform],flush=True)
(r/'package-validation.json').write_text(json.dumps(results,indent=2)+'\n')
