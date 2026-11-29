import subprocess,pathlib
r=pathlib.Path('/home/kambo/workspace/DeathWard/docs/reports/custom-boss-removal')
targets=['deathward','deathward_canyon_boss_tests','deathward_seeded_boss_tests','deathward_monstro_loop_tests','deathward_duke_loop_tests','deathward_expedition_save_tests','deathward_monster_boss_tests','deathward_floor_progression_tests','deathward_expedition_economy_tests','deathward_destruction_tests']
with (r/'build.log').open('w') as log:
 p=subprocess.run(['cmake','--build','build','--target',*targets,'-j4'],stdout=log,stderr=subprocess.STDOUT)
(r/'build.exit').write_text(str(p.returncode))
if p.returncode:raise SystemExit(p.returncode)
with (r/'ctest.log').open('w') as log:
 p=subprocess.run(['ctest','--test-dir','build','--output-on-failure','-j2','-R','^(canyon_bosses|seeded_opening_bosses|monstro_boss_loop|duke_boss_loop|expedition_save_resume|monster_boss_components|floor_progression|expedition_services|expedition_destruction)$'],stdout=log,stderr=subprocess.STDOUT)
(r/'tests.exit').write_text(str(p.returncode))
