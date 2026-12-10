from pathlib import Path
import subprocess,json
r=Path(__file__).resolve().parent
root=r.parents[3]
results={}
jobs=[('build',['cmake','--build','build','--target','deathward','deathward_gds_tests','deathward_trailer_tests','deathward_segmented_boss_tests','deathward_loki_tests','deathward_hornfel_tests','deathward_monster_boss_tests','deathward_canyon_boss_tests','-j3']),
      ('boss-regressions',['ctest','--test-dir','build','--output-on-failure','-j2','-R','^(segmented_bosses|loki_bosses|hornfel_boss|monster_boss_components|canyon_bosses)$']),
      ('visitor',[str(root/'build/deathward_gds_tests'),str(r/'linux-screenshots')]),
      ('trailer',[str(root/'build/deathward_trailer_tests'),'--audio'])]
for name,cmd in jobs:
    with (r/f'linux-{name}.log').open('w') as log:
        result=subprocess.run(cmd,cwd=root,stdout=log,stderr=subprocess.STDOUT)
    results[name]=result.returncode
    (r/'linux-checks.json').write_text(json.dumps(results,indent=2)+'\n')
    print(name,result.returncode,flush=True)
    if result.returncode:raise SystemExit(result.returncode)
