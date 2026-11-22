"""Selected collectible models. Blender 3.6; editable recipe.

Original mesh/UV/material data remain on the case, rope and skull. A small
two-color pill badge is authored on the case lid. No source pack is modified.
"""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix,Vector
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'assets/pickups/collectible-models';OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
cache={};sources=[];outputs=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def prefab(pack,name):
 if pack not in cache:
  src=ROOT/'assets'/pack/'town.glb';before=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=str(src))
  objects={o.name:o for o in set(bpy.data.objects)-before}
  for key,o in objects.items():o.name=pack+'_'+key
  cache[pack]=(json.loads((src.parent/'town.manifest.json').read_text()),objects)
 data,objects=cache[pack];parts0=[p for p in data['placements'] if p['prefab']==name]
 parent=next(p for p in parts0 if 'Lid' not in p['name']);key=parent['object'].split(':')[0]
 parts=[p for p in parts0 if p['object'].split(':')[0]==key]
 matrix=lambda x:Matrix([x[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X');result=[]
 for p in parts:
  o=objects[p['asset']].copy();o.data=o.data.copy();bpy.context.collection.objects.link(o)
  o.name=p['name'];o.data.transform(convert@base@matrix(p['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);result.append(o)
 sources.append(dict(pack=pack,prefab=name,source_sha256=sha(ROOT/'assets'/pack/'town.glb'),parts=parts))
 return result
def points(objects):return [o.matrix_world@v.co for o in objects for v in o.data.vertices]
def bounds(objects):
 p=points(objects);return Vector([min(v[i] for v in p) for i in range(3)]),Vector([max(v[i] for v in p) for i in range(3)])
def transform(objects,m):
 for o in objects:o.data.transform(m@o.matrix_world);o.matrix_world=Matrix.Identity(4)
def clone(objects):
 out=[]
 for o in objects:
  n=o.copy();n.data=o.data.copy();bpy.context.collection.objects.link(n);out.append(n)
 return out
def ground(objects,at=(0,0,0),scale=1):
 lo,hi=bounds(objects);center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
 transform(objects,Matrix.Translation(Vector(at))@Matrix.Scale(scale,4)@Matrix.Translation(-center))
def export(name,objects):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 p=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(p),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects);outputs.append(dict(file=p.name,sha256=sha(p),min_z_up=list(lo),max_z_up=list(hi),polygons=sum(len(o.data.polygons) for o in objects)))
def material(name,color):
 m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
 m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(*color,1);m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.72
 return m
def paint(objects,mat):
 for o in objects:o.data.materials.clear();o.data.materials.append(mat)
def center_fit(objects,span):
 lo,hi=bounds(objects);scale=span/max(hi.x-lo.x,hi.y-lo.y,hi.z-lo.z)
 transform(objects,Matrix.Scale(scale,4)@Matrix.Translation(-(lo+hi)/2))
case=prefab('town','Prefabs/Props/SM_Prop_Suitcase_01.prefab');center_fit(case,1.05)
lo,hi=bounds(case)
cream=material('Pill badge cream',(.93,.87,.72));red=material('Pill badge rust',(.65,.13,.07))
# Shallow two-color capsule laid on the closed lid: visual cue only.
for side,mat in [(-1,red),(1,cream)]:
 bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=1,location=(side*.063,0,hi.z+.012))
 o=bpy.context.object;o.name='Pill half';o.scale=(.083,.052,.015);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);paint([o],mat);case.append(o)
export('medicine-case',case)
rope=prefab('town','Prefabs/Props/SM_Prop_Rope_01.prefab')
# Tilt the complete coil toward the isometric camera; preserve tube/UV geometry.
transform(rope,Matrix.Rotation(math.radians(48),4,'X'));center_fit(rope,1.0)
export('whip-rope',rope)
skull=prefab('town','Prefabs/Props/SM_Prop_Cow_Skull_01.prefab');center_fit(skull,1.05)
export('cricket-relic',skull)
(OUT/'manifest.json').write_text(json.dumps(dict(sources=sources,outputs=outputs,adaptations=['Complete original case/lid uniformly fitted to1.05; authored two-color pill badge','Complete original rope tilted48 degrees and uniformly fitted to1.0','Complete original cattle skull uniformly fitted to1.05','All three centered on the existing item presentation anchor; no gameplay collider change']),indent=2)+'\n')
