"""Export complete owned prefab candidates for review only; preserve original parts."""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix
root=Path(__file__).resolve().parents[4]
out=Path('/tmp/deathward-model-batch-06');out.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
choices=[('lunch_sack', 'town', 'Prefabs/Props/SM_Prop_Sack_01.prefab'), ('lunch_basket', 'town', 'Prefabs/Props/SM_Prop_Basket_01.prefab'), ('dinner_pot', 'frontier', 'Prefabs/Props/SM_Prop_GoldPan_01.prefab'), ('dinner_cup', 'frontier', 'Prefabs/Props/SM_Prop_Cup_01.prefab'), ('dessert_basket', 'town', 'Prefabs/Props/SM_Prop_Basket_03.prefab'), ('dessert_milk', 'town', 'Prefabs/Props/SM_Prop_Milk_Container_01.prefab'), ('ration_sack', 'town', 'Prefabs/Props/SM_Prop_Sack_02.prefab'), ('ration_bone', 'town', 'Prefabs/Props/SM_Prop_Bone_Cracked_01.prefab'), ('blood_bottle', 'town', 'Prefabs/Props/SM_Prop_Bottle_01.prefab'), ('blood_sack', 'town', 'Prefabs/Props/SM_Prop_Sack_03.prefab'), ('iv_bottle', 'town', 'Prefabs/Props/SM_Prop_Bottle_04.prefab'), ('iv_bottle2', 'town', 'Prefabs/Props/SM_Prop_Bottle_06.prefab'), ('yum_bottle', 'town', 'Prefabs/Props/SM_Prop_Bottle_02.prefab'), ('yum_case', 'town', 'Prefabs/Props/SM_Prop_Suitcase_02.prefab')]
records=[];cache={}
bpy.ops.wm.read_factory_settings(use_empty=True)
for name,pack,prefab in choices:
 source=root/'assets'/pack/'town.glb'
 data=json.loads((root/'assets'/pack/'town.manifest.json').read_text())
 parent=next(p for p in data['placements'] if p['prefab']==prefab and 'Lid' not in p['name'])
 instance=parent['object'].split(':')[0]
 parts=[p for p in data['placements'] if p['prefab']==prefab and p['object'].split(':')[0]==instance]
 matrix=lambda flat:Matrix([flat[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X')
 if pack not in cache:
  before=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=str(source));objects={o.name:o for o in set(bpy.data.objects)-before}
  for key,o in objects.items():o.name=pack+'_'+key
  cache[pack]=objects
 objects=cache[pack];bpy.ops.object.select_all(action='DESELECT')
 for p in parts:
  obj=objects[p['asset']];obj.matrix_world=convert@base@matrix(p['transform'])@convert.inverted();obj.select_set(True);bpy.context.view_layer.objects.active=obj
 target=out/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 records.append(dict(name=name,source=str(source.relative_to(root)),source_sha256=sha(source),prefab=prefab,parts=parts,output=str(target),sha256=sha(target),animations=[]))
(Path(__file__).resolve().parent/'static-provenance.json').write_text(json.dumps(records,indent=2)+'\n')
