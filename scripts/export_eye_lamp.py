"""Blender recipe: complete owned Town lamp plus a small two-sided eye badge."""
from pathlib import Path
import bpy, json, hashlib, math
from mathutils import Matrix, Vector
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'assets/pickups/collectible-models'
source=ROOT/'assets/town/town.glb';prefab='Prefabs/Props/SM_Prop_Lantern_Lit_02.prefab'
data=json.loads((source.parent/'town.manifest.json').read_text())
parent=next(p for p in data['placements'] if p['prefab']==prefab)
parts=[p for p in data['placements'] if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
matrix=lambda a:Matrix([a[i:i+4] for i in range(0,16,4)])
base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X')
bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(source));objects=[]
for part in parts:
 o=bpy.data.objects[part['asset']];o.data.transform(convert@base@matrix(part['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);objects.append(o)
points=[v.co for o in objects for v in o.data.vertices]
lo=Vector([min(p[i] for p in points) for i in range(3)]);hi=Vector([max(p[i] for p in points) for i in range(3)])
fit=Matrix.Scale(1.05/(hi.z-lo.z),4)@Matrix.Translation(-(lo+hi)/2)
for o in objects:o.data.transform(fit)
def mat(name,rgb):
 m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True;m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(*rgb,1);return m
cream=mat('Eye enamel',(.94,.85,.65));ink=mat('Eye pupil',(.035,.065,.075));brass=mat('Eye badge brass',(.48,.25,.065))
for side in [-1,1]:
 for label,scale,y,material in [('backplate',(.195,.018,.105),.155,brass),('eye',(.167,.019,.077),.173,cream),('pupil',(.047,.020,.061),.190,ink)]:
  bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=1,location=(0,side*y,-.12));o=bpy.context.object;o.name='Eye '+label;o.scale=scale
  bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(material);objects.append(o)
bpy.ops.object.select_all(action='DESELECT')
for o in objects:o.select_set(True)
target=OUT/'eye-lamp.glb';bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
(OUT/'eye-lamp.manifest.json').write_text(json.dumps(dict(recipe='scripts/export_eye_lamp.py',source=str(source.relative_to(ROOT)),source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),prefab=prefab,parts=parts,file=target.name,sha256=hashlib.sha256(target.read_bytes()).hexdigest(),adaptations=['Complete original body/glass centered and uniformly fitted to1.05 height','Authored two-sided brass/cream/dark eye badge; visual cue only']),indent=2)+'\n')
