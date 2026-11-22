from pathlib import Path
script=Path(__file__).resolve().parents[4]/'scripts/convert_enemy_characters.py'
ns={'__file__':str(script),'__name__':'candidate_export'}
exec(compile(script.read_text().rsplit('\nmain()',1)[0],str(script),'exec'),ns)
ns['OUT']=Path('/tmp/deathward-gaper-candidates')
root=Path('/mnt/c/Users/bohus/My project/Assets/PolygonWesternFrontier')
for name,mesh in [('thug_02','Character_Thug_Male_02'),('frontier_bandit','Character_Bandit_Male_01')]:
 print(ns['export'](name,mesh,root/'Models/Characters.fbx',root/'Textures/PolygonWesternFrontier_Texture_01_A.png'))
