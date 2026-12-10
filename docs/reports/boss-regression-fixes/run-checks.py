from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[3];r=Path(__file__).resolve().parent
targets=['deathward','deathward_segmented_boss_tests','deathward_loki_tests','deathward_hornfel_tests','deathward_monster_boss_tests','deathward_floor_progression_tests','deathward_canyon_boss_tests','deathward_seeded_boss_tests','deathward_monstro_loop_tests','deathward_duke_loop_tests','deathward_expedition_save_tests','deathward_expedition_economy_tests','deathward_destruction_tests']
with (r/'build.log').open('w') as log:p=subprocess.run(['cmake','--build','build','--target',*targets,'-j4'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'build.exit').write_text(str(p.returncode))
if p.returncode:raise SystemExit(p.returncode)
with (r/'ctest.log').open('w') as log:p=subprocess.run(['ctest','--test-dir','build','--output-on-failure','-j2','-R','^(segmented_bosses|loki_bosses|hornfel_boss|monster_boss_components|floor_progression|canyon_bosses|seeded_opening_bosses|monstro_boss_loop|duke_boss_loop|expedition_save_resume|expedition_services|expedition_destruction)$'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
(r/'tests.exit').write_text(str(p.returncode))
