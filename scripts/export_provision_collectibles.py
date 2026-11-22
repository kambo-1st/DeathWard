"""Blender recipe: seven selected provision and medical collectibles.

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

# Preserve complete source bodies; small authored labels distinguish the effects.
teal=material('Infusion tube',(.11,.32,.27));stew=material('Meal surface',(.38,.18,.055));grain=material('Meal garnish',(.84,.62,.28))
def emblem(objects,name,points,y,mat):
 n=len(points);vertices=[(x,y+layer*.008,z) for layer in [-1,1] for x,z in points]
 faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(vertices,[],faces);mesh.update();mesh.materials.append(mat)
 o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o);objects.append(o)
def label(objects,lo,hi,symbol,back=cream,mark=red):
 w=min(.32,(hi.x-lo.x)*.87);h=min(.31,(hi.z-lo.z)*.42);z=-.12*(hi.z-lo.z)
 for side in [-1,1]:
  y=(hi.y if side>0 else lo.y)+side*.006
  cube(objects,'Effect label',(0,y,z),(w,.014,h),back)
  yy=y+side*.016
  if symbol=='heart':
   shape=[(0,.25),(.25,.5),(.55,.5),(.7,.23),(.62,-.1),(0,-.65),(-.62,-.1),(-.7,.23),(-.55,.5),(-.25,.5)]
   emblem(objects,'Healing heart',[(x*w*.55,z+v*h*.63) for x,v in shape],yy,mark)
  elif symbol=='drop':
   shape=[(0,.6),(.55,-.1),(.5,-.45),(.25,-.6),(-.25,-.6),(-.5,-.45),(-.55,-.1)]
   emblem(objects,'Blood drop',[(x*w*.65,z+v*h*.65) for x,v in shape],yy,mark)
  elif symbol=='cross':
   cube(objects,'Medical vertical',(0,yy,z),(w*.22,.014,h*.7),mark);cube(objects,'Medical horizontal',(0,yy,z),(w*.68,.014,h*.22),mark)
  elif symbol=='worn':
   for angle in [-.8,.8]:cube(objects,'Spoiled ration mark',(0,yy,z),(w*.12,.014,h*.8),mark,angle)
  elif symbol=='milk':
   cube(objects,'Dairy mark',(0,yy,z),(w*.45,.014,h*.65),mark)
  else:
   for dx in [-.18,0,.18]:cube(objects,'Grain mark',(dx*w,yy,z),(w*.11,.014,h*.7),mark,.2)
def tube(objects,points,radius):
 curve=bpy.data.curves.new('Infusion tube','CURVE');curve.dimensions='3D';curve.bevel_depth=radius;curve.bevel_resolution=0;curve.resolution_u=1
 line=curve.splines.new('POLY');line.points.add(len(points)-1)
 for v,at in zip(line.points,points):v.co=(*at,1)
 o=bpy.data.objects.new('Infusion tube',curve);bpy.context.collection.objects.link(o);bpy.context.view_layer.objects.active=o;o.select_set(True)
 bpy.ops.object.convert(target='MESH');o=bpy.context.object;o.data.materials.append(teal);objects.append(o)
def body(pref,height=.9,span=.9,pack='town'):
 objects=prefab(pack,'Prefabs/Props/SM_Prop_'+pref+'.prefab');lo,hi=fit(objects,height,span);return objects,lo,hi
lunch,lo,hi=body('Sack_01',.8,.85);label(lunch,lo,hi,'grain',cream,brass);export('lunch-provisions',lunch)
bowl,lo,hi=body('GoldPan_01',.55,1.0,'frontier')
# Food sits inside the pan, covering its original panning contents without
# deleting any original faces. Keep the broad metal rim unobscured.
radius=(hi.x-lo.x)*.32;z=lo.z+(hi.z-lo.z)*.50
bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=radius,depth=.025,location=(0,0,z));o=bpy.context.object;o.name='Meal in camp bowl';bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(stew);bowl.append(o)
for x,y in [(-.09,.06),(.08,.04),(.02,-.11)]:cube(bowl,'Meal garnish',(x,y,z+.035),(.10,.08,.045),grain)
export('dinner-bowl',bowl)
milk,lo,hi=body('Milk_Container_01',.9,.8);label(milk,lo,hi,'milk',cream,brass);export('dessert-milk',milk)
ration,lo,hi=body('Sack_02',.75,.8);label(ration,lo,hi,'worn',brass,ink);export('rotten-rations',ration)
blood,lo,hi=body('Bottle_01',1.0,.65);label(blood,lo,hi,'drop',red,cream);export('blood-tonic',blood)
iv,lo,hi=body('Bottle_04',1.0,.65);label(iv,lo,hi,'cross',cream,teal)
x=hi.x+.07;y=lo.y-.02
# A contained loop distinguishes the portable active from ordinary tonics.
tube(iv,[(0,0,hi.z-.025),(x,0,hi.z-.025),(x+.06,y,.26),(x+.06,y,-.25),(x,y,-.39),(x-.1,y,-.39),(x-.15,y,-.26),(x-.15,y,-.05)],.017)
export('iv-infusion',iv)
yum,lo,hi=body('Bottle_02',1.0,.65);label(yum,lo,hi,'heart',cream,red);export('yum-flask',yum)
(OUT/'provision-collectibles.manifest.json').write_text(json.dumps(dict(recipe='scripts/export_provision_collectibles.py',selection=['1A','2A','3B','4A','5B','6A','7B'],sources=sources,outputs=outputs,adaptations=['Complete uniformly fitted source props; original materials and UV retained','Small authored grain/dairy/spoilage/blood/healing labels','Meal surface and garnish inside original pan','Authored compact infusion tube; no new mechanic or collider']),indent=2)+'\n')
