"""Export complete owned prefab candidates for review only; preserve original parts."""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix
root=Path(__file__).resolve().parents[4]
out=Path('/tmp/deathward-model-batch-07-research');out.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
choices=[('vegetables1', 'town', 'Prefabs/Props/SM_Prop_Vegetables_Box_01.prefab'), ('vegetables2', 'town', 'Prefabs/Props/SM_Prop_Vegetables_Box_02.prefab'), ('vegetables3', 'town', 'Prefabs/Props/SM_Prop_Vegetables_Box_03.prefab'), ('vegetables4', 'town', 'Prefabs/Props/SM_Prop_Vegetables_Box_04.prefab'), ('vegetables5', 'town', 'Prefabs/Props/SM_Prop_Vegetables_Box_05.prefab'), ('podium', 'town', 'Prefabs/Props/SM_Prop_Church_Podium_01.prefab'), ('map', 'town', 'Prefabs/Props/SM_Prop_Map_02.prefab'), ('washing', 'frontier', 'Prefabs/Props/SM_Prop_WashingLine_01.prefab'), ('machine', 'frontier', 'Prefabs/Props/SM_Prop_Quarry_Machine_01.prefab'), ('rail', 'town', 'Prefabs/Props/SM_Prop_Curtain_Rail_01.prefab'), ('saddle', 'town', 'Prefabs/Props/SM_Prop_Saddle_01.prefab'), ('pipes', 'frontier', 'Prefabs/Props/SM_Prop_Pipes_01.prefab'), ('cards', 'town', 'Prefabs/Props/SM_Prop_Card_Pile_01.prefab'), ('fur', 'town', 'Prefabs/Props/SM_Prop_Fur_Roll_01.prefab')]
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
(Path(__file__).resolve().parent/'inspection-provenance.json').write_text(json.dumps(records,indent=2)+'\n')
