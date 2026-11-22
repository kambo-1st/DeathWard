"""Owned coffin and quarry-machine conversion. Blender 3.6; editable recipe.

Original mesh/UV/material data remain on the coffin, engine and crate. The
owned bottle is repainted as a reservoir; small pipes/heart plates are authored
functional fittings. No source packs are modified.
"""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix,Vector
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'assets/props/support-models';OUT.mkdir(parents=True,exist_ok=True)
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
red=material('Blood reservoir ruby',(.63,.045,.035));brass=material('Pump brass fittings',(.57,.34,.13));paper=material('Donation marker enamel',(.91,.83,.65))
def cube(name,at,size,mat):
 bpy.ops.mesh.primitive_cube_add(size=1,location=at);o=bpy.context.object;o.name=name;o.scale=size;bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);paint([o],mat);return o
def cylinder(name,a,b,r,mat):
 delta=Vector(b)-Vector(a);bpy.ops.mesh.primitive_cylinder_add(vertices=10,radius=r,depth=delta.length,location=(Vector(a)+Vector(b))/2);o=bpy.context.object;o.name=name;o.rotation_euler=delta.to_track_quat('Z','Y').to_euler();bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);paint([o],mat);return o

coffin=prefab('town','Prefabs/Props/SM_Prop_Coffin_01.prefab')
transform(coffin,Matrix.Rotation(math.pi/2,4,'X'));lo,hi=bounds(coffin);ground(coffin,(0,0,.025),1.5/(hi.z-lo.z));transform(coffin,Matrix.Rotation(math.pi/4,4,'Z'))
export('coffin',coffin)
body=clone([coffin[0]]);lid=clone([coffin[1]])
transform(body,Matrix.Rotation(1.40,4,'X'));ground(body,(-.1,.05,-.055),.65)
transform(lid,Matrix.Rotation(math.pi/2,4,'X')@Matrix.Rotation(-.8,4,'Z'));ground(lid,(.22,-.16,.025),.65)
export('coffin-broken',body+lid)

engine=prefab('frontier','Prefabs/Props/SM_Prop_Quarry_Machine_01.prefab');lo,hi=bounds(engine);ground(engine,(0,0,.31),1.04/max(hi.x-lo.x,hi.y-lo.y))
crate=prefab('town','Prefabs/Props/SM_Prop_Crate_01.prefab');lo,hi=bounds(crate);center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
transform(crate,Matrix.Diagonal((.74/(hi.x-lo.x),1.04/(hi.y-lo.y),.30/(hi.z-lo.z),1))@Matrix.Translation(-center))
reservoir=prefab('town','Prefabs/Props/SM_Prop_Bottle_04.prefab');lo,hi=bounds(reservoir);ground(reservoir,(0,-.20,1.04),.78/(hi.z-lo.z));paint(reservoir,red)
fittings=[cylinder('Blood feed riser',(.28,-.20,.71),(.28,-.20,1.25),.035,brass),cylinder('Blood feed elbow',(.28,-.20,1.25),(0,-.20,1.25),.035,brass)]
lo,hi=bounds(reservoir);fittings.append(cylinder('Reservoir foot',(0,-.20,1.00),(0,-.20,1.06),max(hi.x-lo.x,hi.y-lo.y)*.55,brass))
fittings.append(cylinder('Reservoir cap',(0,-.20,1.80),(0,-.20,1.87),.105,brass))
# A raised heart on both sides is an authored interaction cue, not source art.
heart=[(0,-.13),(-.16,.015),(-.17,.09),(-.10,.15),(-.04,.15),(0,.10),(.04,.15),(.10,.15),(.17,.09),(.16,.015)]
for sign in [-1,1]:
 y=sign*.535;fittings.append(cube('Cream donation plate',(0,y,.51),(.43,.025,.42),paper))
 mesh=bpy.data.meshes.new('Heart plate mesh');verts=[(x,y+sign*.018,z+.51) for x,z in heart];mesh.from_pydata(verts,[],[tuple(range(len(verts)))]);mesh.update()
 o=bpy.data.objects.new('Donation heart',mesh);bpy.context.collection.objects.link(o);paint([o],red);fittings.append(o)
export('blood-pump',engine+crate+fittings)
export('blood-reservoir',reservoir)
brokenEngine=clone(engine);transform(brokenEngine,Matrix.Rotation(.20,4,'Y'));ground(brokenEngine,(0,.02,.07),.85)
brokenCrate=clone(crate);transform(brokenCrate,Matrix.Rotation(.15,4,'Z'));ground(brokenCrate,(0,0,-.10),.65)
brokenTank=clone(reservoir);transform(brokenTank,Matrix.Rotation(math.pi/2,4,'X'));ground(brokenTank,(.21,-.25,.025),.65)
export('blood-pump-broken',brokenEngine+brokenCrate+brokenTank)
(OUT/'manifest.json').write_text(json.dumps(dict(sources=sources,outputs=outputs,adaptations=['Coffin upright fit and fallen body/lid aftermath','Quarry machine on resized owned crate; owned bottle repainted ruby','Authored small brass feed pipes, cap and two heart plaques','Broken pump uses displaced original components; no new gameplay geometry']),indent=2)+'\n')
