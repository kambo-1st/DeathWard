from pathlib import Path
import subprocess,time
r=Path(__file__).resolve().parent;root=r.parents[2]
while not (r/'build.exit').exists():time.sleep(2)
if (r/'build.exit').read_text().strip()!='0':raise SystemExit('Native/test build failed')
# Re-link the game after the core target checks so it uses the final source build identity.
with (r/'build-final.log').open('w') as log:
 p=subprocess.run(['cmake','--build','build','--target','deathward','-j4'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'build-final.exit').write_text(str(p.returncode))
if p.returncode:raise SystemExit(p.returncode)
with (r/'review-driver.log').open('w') as log:
 p=subprocess.run(['/usr/bin/python3',str(r/'run-review.py')],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'review-driver.exit').write_text(str(p.returncode))
