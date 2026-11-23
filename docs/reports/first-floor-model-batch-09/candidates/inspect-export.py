"""Export complete owned prefab candidates for review only; preserve original parts."""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix
root=Path(__file__).resolve().parents[4]
out=Path('/tmp/deathward-model-batch-09-research');out.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
choices=[
 ('medicine_pouch','town','Prefabs/Props/SM_Prop_Sack_03.prefab'),
 ('medicine_bottle','town','Prefabs/Props/SM_Prop_Bottle_03.prefab'),
 ('coin_token','town','Prefabs/Props/SM_Prop_Poker_Chip_01.prefab'),
 ('coin_nugget','frontier','Prefabs/Props/SM_Prop_Gold_Nugget_01.prefab'),
 ('tnt_box','frontier','Prefabs/Props/SM_Prop_Tnt_Box.prefab'),
 ('tnt_detonator','frontier','Prefabs/Props/SM_Prop_Tnt_Detonator_01.prefab')]
records=[]
for name,pack,prefab in choices:
 source=root/'assets'/pack/'town.glb'
 data=json.loads((root/'assets'/pack/'town.manifest.json').read_text())
 parent=next(p for p in data['placements'] if p['prefab']==prefab and 'Lid' not in p['name'])
 instance=parent['object'].split(':')[0]
 parts=[p for p in data['placements'] if p['prefab']==prefab and p['object'].split(':')[0]==instance]
 matrix=lambda flat:Matrix([flat[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X')
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(source));bpy.ops.object.select_all(action='DESELECT')
 for p in parts:
  obj=bpy.data.objects[p['asset']];obj.matrix_world=convert@base@matrix(p['transform'])@convert.inverted();obj.select_set(True);bpy.context.view_layer.objects.active=obj
 target=out/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 records.append(dict(name=name,source=str(source.relative_to(root)),source_sha256=sha(source),prefab=prefab,parts=parts,output=str(target),sha256=sha(target),animations=[]))
(Path(__file__).resolve().parent/'inspection-provenance.json').write_text(json.dumps(records,indent=2)+'\n')
