"""Preview-only exports; do not replace runtime mappings or accepted GLBs."""
from pathlib import Path
import json
import argparse
import sys
root=Path(__file__).resolve().parents[4]
parser=argparse.ArgumentParser()
parser.add_argument('--pack-root',type=Path,default=Path('/mnt/c/Users/bohus/My project/Assets/PolygonWesternFrontier'))
parser.add_argument('--output',type=Path,default=Path('/tmp/deathward-model-batch-01'))
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
args.output.mkdir(parents=True,exist_ok=True)
script=root/'scripts/convert_enemy_characters.py'
ns={'__file__':str(script),'__name__':'candidate_export'}
exec(compile(script.read_text().rsplit('\nmain()',1)[0],str(script),'exec'),ns)
ns['OUT']=args.output
characters=[]
for name,mesh in [('miner_01','Character_GoldMiner_Male_01'),('hunter','Character_Hunter_Male_01'),('miner_02','Character_GoldMiner_Male_02')]:
 characters.append(ns['export'](name,mesh,args.pack_root/'Models/Characters.fbx',args.pack_root/'Textures/PolygonWesternFrontier_Texture_01_A.png'))
(Path(__file__).resolve().parent/'character-provenance.json').write_text(json.dumps({'source':str(args.pack_root/'Models/Characters.fbx'),'source_sha256':ns['sha'](args.pack_root/'Models/Characters.fbx'),'texture':str(args.pack_root/'Textures/PolygonWesternFrontier_Texture_01_A.png'),'texture_sha256':ns['sha'](args.pack_root/'Textures/PolygonWesternFrontier_Texture_01_A.png'),'animation_source':'assets/bandit/bandit.glb','animation_sha256':ns['sha'](root/'assets/bandit/bandit.glb'),'output_directory':str(args.output),'characters':characters},indent=2)+'\n')
