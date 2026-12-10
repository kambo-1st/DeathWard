from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
with (r/'segmented-final-build.log').open('w') as log:p=subprocess.run(['cmake','--build','build','--target','deathward_segmented_boss_tests','-j4'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
if p.returncode:raise SystemExit(p.returncode)
with (r/'segmented-final-test.log').open('w') as log:p=subprocess.run(['ctest','--test-dir','build','--output-on-failure','-V','-R','^segmented_bosses$'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'segmented-final-test.exit').write_text(str(p.returncode))
raise SystemExit(p.returncode)
