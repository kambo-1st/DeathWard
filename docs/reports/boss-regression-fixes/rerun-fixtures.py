from pathlib import Path
import subprocess
r=Path(__file__).resolve().parent;root=r.parents[2]
with (r/'fixture-build.log').open('w') as log:subprocess.run(['cmake','--build','build','--target','deathward_segmented_boss_tests','deathward_loki_tests','deathward_hornfel_tests','-j4'],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
with (r/'fixture-tests.log').open('w') as log:p=subprocess.run(['ctest','--test-dir','build','--output-on-failure','-j2','-R','^(segmented_bosses|loki_bosses|hornfel_boss)$'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'fixture-tests.exit').write_text(str(p.returncode))
