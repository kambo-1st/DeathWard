"""Blender recipe: selected TNT box, tonic bottle and sale register.

Complete original prefab geometry/UV/materials, fitted to existing item anchors.
Small authored mesh badges identify the passive effects; source packs stay intact.
"""
from pathlib import Path
import bpy, json, math, hashlib
from mathutils import Matrix, Vector
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'assets/pickups/collectible-models'
bpy.ops.wm.read_factory_settings(use_empty=True)
cache={};sources=[];outputs=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def prefab(pack,name):
 if pack not in cache:
  src=ROOT/'assets'/pack/'town.glb';before=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=str(src))
  objects={o.name:o for o in set(bpy.data.objects)-before}
  for key,o in objects.items():o.name=pack+'_'+key
  cache[pack]=(json.loads((src.parent/'town.manifest.json').read_text()),objects)
 data,objects=cache[pack];parent=next(p for p in data['placements'] if p['prefab']==name)
 parts=[p for p in data['placements'] if p['prefab']==name and p['object'].split(':')[0]==parent['object'].split(':')[0]]
 matrix=lambda x:Matrix([x[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X');result=[]
 for p in parts:
  o=objects[p['asset']].copy();o.data=o.data.copy();bpy.context.collection.objects.link(o);o.name=p['name']
  o.data.transform(convert@base@matrix(p['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);result.append(o)
 sources.append(dict(pack=pack,prefab=name,source_sha256=sha(ROOT/'assets'/pack/'town.glb'),parts=parts))
 return result
def bounds(objects):
 points=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 return Vector([min(p[i] for p in points) for i in range(3)]),Vector([max(p[i] for p in points) for i in range(3)])
def fit(objects,height,span):
 lo,hi=bounds(objects);scale=min(height/(hi.z-lo.z),span/max(hi.x-lo.x,hi.y-lo.y))
 for o in objects:o.data.transform(Matrix.Scale(scale,4)@Matrix.Translation(-(lo+hi)/2))
 return bounds(objects)
def material(name,rgb):
 m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True
 m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(*rgb,1)
 m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.72
 return m
cream=material('Collectible badge cream',(.94,.85,.65));red=material('Collectible badge red',(.68,.08,.06));ink=material('Collectible badge ink',(.035,.065,.075));brass=material('Collectible badge brass',(.48,.25,.065))
def cube(objects,name,at,size,mat,angle=0):
 bpy.ops.mesh.primitive_cube_add(size=1,location=at);o=bpy.context.object;o.name=name;o.scale=size;o.rotation_euler.y=angle
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(mat);objects.append(o)
def oval(objects,name,at,size,mat):
 bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=6,radius=1,location=at);o=bpy.context.object;o.name=name;o.scale=size
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(mat);objects.append(o)
def export(name,objects):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 target=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects);outputs.append(dict(file=target.name,sha256=sha(target),min_z_up=list(lo),max_z_up=list(hi),polygons=sum(len(o.data.polygons) for o in objects)))
tnt=prefab('frontier','Prefabs/Props/SM_Prop_Tnt_Box.prefab');lo,hi=fit(tnt,.65,1.05)
for side in [-1,1]:
 y=(hi.y if side>0 else lo.y)+side*.012
 cube(tnt,'Paired dynamite badge',(0,y,-.015),(.35,.018,.22),cream)
 for x in [-.065,.065]:
  cube(tnt,'Dynamite mark',(x,y+side*.014,-.025),(.052,.014,.14),red)
  cube(tnt,'Fuse mark',(x+.01,y+side*.016,.063),(.02,.012,.045),ink)
export('bogo-tnt-box',tnt)
tonic=prefab('town','Prefabs/Props/SM_Prop_Bottle_05.prefab');lo,hi=fit(tonic,1.0,.7)
heart=[(0,.055),(.055,.11),(.115,.11),(.155,.06),(.14,-.015),(0,-.15),(-.14,-.015),(-.155,.06),(-.115,.11),(-.055,.11)]
for side in [-1,1]:
 y=(hi.y if side>0 else lo.y)+side*.008
 cube(tonic,'Health tonic label',(0,y,-.08),(.36,.014,.34),cream)
 points=[(x,y+side*(.013+layer*.008),z-.06) for layer in [0,1] for x,z in heart];n=len(heart)
 faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
 mesh=bpy.data.meshes.new('Heart emblem');mesh.from_pydata(points,[],faces);mesh.update()
 o=bpy.data.objects.new('Health heart',mesh);bpy.context.collection.objects.link(o);mesh.materials.append(red);tonic.append(o)
export('breakfast-tonic',tonic)
register=prefab('town','Prefabs/Props/SM_Prop_Cash_Register_01.prefab');lo,hi=fit(register,.85,.9)
# A compact tag on the front corner preserves the original keys and drawer.
x=hi.x-.08;y=lo.y-.025;z=.18
cube(register,'Discount tag backing',(x,y,z),(.25,.018,.30),brass)
cube(register,'Discount tag',(x,y-.012,z),(.225,.016,.275),cream)
cube(register,'Percent slash',(x,y-.024,z),(.025,.014,.23),ink,math.radians(35))
for dx,dz in [(-.062,.077),(.062,-.077)]:
 oval(register,'Percent ring',(x+dx,y-.027,z+dz),(.041,.012,.041),ink)
 oval(register,'Percent hole',(x+dx,y-.037,z+dz),(.018,.008,.018),cream)
export('sale-register',register)
(OUT/'supply-collectibles.manifest.json').write_text(json.dumps(dict(recipe='scripts/export_supply_collectibles.py',sources=sources,outputs=outputs,adaptations=['Complete source props uniformly fitted and centered','Authored two-stick passive badge on TNT box','Authored two-sided heart label on tonic bottle','Authored percent tag on register; no interactive machine behavior']),indent=2)+'\n')
