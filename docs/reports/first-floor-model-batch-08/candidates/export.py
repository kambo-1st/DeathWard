"""Export complete owned prefab candidates for review only; preserve original parts."""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix
root=Path(__file__).resolve().parents[4]
out=Path('/tmp/deathward-model-batch-08');out.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
choices=[
 ('pot_round','frontier','Prefabs/Props/SM_Prop_PlantPot_03.prefab'),
 ('pot_wide','frontier','Prefabs/Props/SM_Prop_PlantPot_01.prefab'),
 ('tnt_box','frontier','Prefabs/Props/SM_Prop_Tnt_Box.prefab'),
 ('closed_crate','frontier','Prefabs/Props/SM_Prop_Crate_02.prefab'),
 ('powder_tnt_barrel','frontier','Prefabs/Props/SM_Prop_Tnt_Barrel_01.prefab'),
 ('powder_wood_barrel','town','Prefabs/Props/SM_Prop_Barrel_01.prefab'),
 ('pot_town','town','Prefabs/Props/SM_Prop_Pot_01.prefab'),
 ('pot_02','frontier','Prefabs/Props/SM_Prop_PlantPot_02.prefab'),
 ('pot_04','frontier','Prefabs/Props/SM_Prop_PlantPot_04.prefab')]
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
(Path(__file__).resolve().parent/'static-provenance.json').write_text(json.dumps(records,indent=2)+'\n')
