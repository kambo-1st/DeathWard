from pathlib import Path
import subprocess,json
r=Path(__file__).resolve().parent
root=r.parents[3]
with (r/'linux-visitor-check.log').open('w') as log:
    result=subprocess.run([str(root/'build/deathward_gds_tests'),str(r/'linux-screenshots')],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'linux-visitor-exit.json').write_text(json.dumps({'exit_code':result.returncode})+'\n')
if result.returncode==0:
    with (r/'selected-map.txt').open('w') as log:subprocess.run([str(root/'build/deathward_gds_tests'),'--catalog','72','72'],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
