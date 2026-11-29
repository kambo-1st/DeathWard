"""Inspect complete owned prefabs without modifying pack or production assets."""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix
ROOT=Path(__file__).resolve().parents[4];REPORT=Path(__file__).resolve().parent
OUT=Path('/tmp/deathward-model-batch-10-research');OUT.mkdir(exist_ok=True)
source=ROOT/'assets/town/town.glb';manifest=source.with_name('town.manifest.json')
placements=json.loads(manifest.read_text())['placements']
choices=[(f'bottle-{i:02}',f'Prefabs/Props/SM_Prop_Bottle_{i:02}.prefab') for i in range(1,8)]
choices += [(f'card-{i:02}',f'Prefabs/Props/SM_Prop_Card_{i:02}.prefab') for i in range(1,4)]
choices += [(f'pile-{i:02}',f'Prefabs/Environments/SM_Env_DustPile_Small_{i:02}.prefab') for i in range(1,5)]
bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(source))
records=[];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
matrix=lambda a:Matrix([a[i:i+4] for i in range(0,16,4)])
convert=Matrix.Rotation(math.pi/2,4,'X')
for name,prefab in choices:
 parent=next(p for p in placements if p['prefab']==prefab)
 parts=[p for p in placements if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
 base=matrix(parent['transform']).inverted();objects=[]
 bpy.ops.object.select_all(action='DESELECT')
 for part in parts:
  original=bpy.data.objects[part['asset']];obj=original.copy();obj.data=original.data.copy();bpy.context.collection.objects.link(obj)
  obj.matrix_world=convert@base@matrix(part['transform'])@convert.inverted();obj.select_set(True);objects.append(obj)
 target=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 points=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 records.append(dict(name=name,source=str(source.relative_to(ROOT)),source_sha256=sha(source),manifest_sha256=sha(manifest),prefab=prefab,parts=parts,output=str(target),sha256=sha(target),faces=sum(len(o.data.polygons) for o in objects),min_z_up=[min(v[i] for v in points) for i in range(3)],max_z_up=[max(v[i] for v in points) for i in range(3)]))
 for o in objects:bpy.data.objects.remove(o,do_unlink=True)
(REPORT/'inspection-provenance.json').write_text(json.dumps(records,indent=2)+'\n')
