"""Batch10 selected medicine flask and Temperance meshes. Run with Blender.
Preserves original pack inputs; no poop/remnant exports or changes.
"""
from pathlib import Path
import bpy,hashlib,json,math
from mathutils import Matrix,Vector
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'assets/props/medicine-models';OUT.mkdir(parents=True,exist_ok=True)
source_records=[];records=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def begin(source):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 prefab={'bottle-06':'Prefabs/Props/SM_Prop_Bottle_06.prefab','card-02':'Prefabs/Props/SM_Prop_Card_02.prefab'}[source]
 path=ROOT/'assets/town/town.glb';manifest=path.with_name('town.manifest.json')
 placements=json.loads(manifest.read_text())['placements'];parent=next(p for p in placements if p['prefab']==prefab)
 parts=[p for p in placements if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
 matrix=lambda a:Matrix([a[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X')
 bpy.ops.import_scene.gltf(filepath=str(path));objects=[]
 for part in parts:
  o=bpy.data.objects[part['asset']];o.data=o.data.copy();o.data.transform(convert@base@matrix(part['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);objects.append(o)
 source_records.append(dict(name=source,source=str(path.relative_to(ROOT)),source_sha256=sha(path),manifest_sha256=sha(manifest),prefab=prefab,parts=parts))
 return objects
def bounds(objects):
 ps=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 return Vector([min(v[i] for v in ps) for i in range(3)]),Vector([max(v[i] for v in ps) for i in range(3)])
def fit(objects,height,span):
 lo,hi=bounds(objects);scale=min(height/max(.001,hi.z-lo.z),span/max(hi.x-lo.x,hi.y-lo.y))
 for o in objects:o.data.transform(Matrix.Scale(scale,4)@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))))
 return bounds(objects)
def material(name,color):
 m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True;n=m.node_tree.nodes['Principled BSDF'];n.inputs['Base Color'].default_value=(*color,1);n.inputs['Roughness'].default_value=.8
 return m
def cube(objects,name,p,size,mat):
 bpy.ops.mesh.primitive_cube_add(size=1,location=p);o=bpy.context.object;o.name=name;o.scale=size;bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(mat);objects.append(o)
def line(objects,name,points,radius,mat):
 c=bpy.data.curves.new(name,'CURVE');c.dimensions='3D';c.bevel_depth=radius;c.bevel_resolution=0;c.resolution_u=1;s=c.splines.new('POLY');s.points.add(len(points)-1)
 for v,p in zip(s.points,points):v.co=(*p,1)
 o=bpy.data.objects.new(name,c);bpy.context.collection.objects.link(o);bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;bpy.ops.object.convert(target='MESH');o=bpy.context.object;o.data.materials.append(mat);objects.append(o)
def text(objects,body,p,size,mat):
 c=bpy.data.curves.new('Authored '+body,'FONT');c.body=body;c.align_x='CENTER';c.align_y='CENTER';c.size=size;c.extrude=.001;c.font=bpy.data.fonts.load(str(ROOT/'assets/ui/deathward-display/DeathWardDisplay-Regular.otf'))
 o=bpy.data.objects.new('Authored '+body,c);bpy.context.collection.objects.link(o);o.location=p;o.rotation_euler.x=math.pi/2
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;bpy.ops.object.convert(target='MESH');o=bpy.context.object;o.data.materials.append(mat);objects.append(o)
def export(name,objects,source=None,**extra):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 p=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(p),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects);d=dict(name=name,output=str(p.relative_to(ROOT)),sha256=sha(p),min_z_up=list(lo),max_z_up=list(hi),**extra)
 if source:
  original=next(v for v in source_records if v['name']==source)
  d.update(source=original['source'],source_sha256=original['source_sha256'],manifest_sha256=original['manifest_sha256'],prefab=original['prefab'],parts=original['parts'])
 records.append(d)
# Existing thirteen pill identities, including the two spotted variants. These
# colours never encode the seeded effect or whether the player identified it.
colors=[[(68,116,182),(68,116,182)],[(228,226,211),(68,116,182)],[(216,124,43),(216,124,43)],[(228,226,211),(228,226,211)],[(177,49,44),(177,49,44)],[(220,126,163),(177,49,44)],[(68,116,182),(210,176,55)],[(210,176,55),(216,124,43)],[(228,226,211),(210,176,55)],[(228,226,211),(228,226,211)],[(166,166,162),(166,166,162)],[(67,139,83),(67,139,83)],[(210,176,55),(210,176,55)]]
for color,pair in enumerate(colors,1):
 objects=begin('bottle-06');source_face_count=sum(len(o.data.polygons) for o in objects);lo,hi=fit(objects,.72,.48)
 bands=[material('Identity colour '+str(i),tuple(c/255 for c in rgb)) for i,rgb in enumerate(pair)]
 border=material('Label edge',(.22,.18,.12));width=(hi.x-lo.x)*.70;height=.24;z=hi.z*.36
 for side in [-1,1]:
  y=(lo.y if side<0 else hi.y)+side*.006
  cube(objects,'Two-colour label edge',(0,y,z),(width+.025,.012,height+.025),border)
  for i,m in enumerate(bands):cube(objects,'Identity band '+str(i),((i-.5)*width/2,y+side*.009,z),(width/2,.008,height),m)
  if color in [5,10]:
   rgb=(236,226,201) if color==5 else (85,126,176);spot=material('Identity spots',tuple(c/255 for c in rgb))
   for x,zz in [(-.065,z+.06),(0,z-.045),(.065,z+.04)]:
    bpy.ops.mesh.primitive_uv_sphere_add(segments=6,ring_count=4,radius=1,location=(x,y+side*.016,zz));o=bpy.context.object;o.name='Identity spot';o.scale=(.021,.006,.021);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(spot);objects.append(o)
 export('pill-'+str(color),objects,'bottle-06',source_body_faces=source_face_count,pill_color=color,palette=pair,spotted=color in [5,10],adaptations=['Uniform size','Two-sided identification labels using the existing thirteen colours and spots'],meaning='held pill; effect stays unknown until used; no health upgrade')
# Both surfaces use the complete owned Card02 body, with explicitly authored face art.
for variant in ['cups']:
 objects=begin('card-02')
 for o in objects:o.data.transform(Matrix.Rotation(math.pi/2,4,'X'))
 lo,hi=fit(objects,.82,.58)
 cream=material('Card paper',(.89,.80,.61));dark=material('Card dark stock',(.19,.125,.11));gold=material('Card border',(.68,.43,.16));red=material('Red ink',(.62,.08,.055));ink=material('Card ink',(.16,.12,.09))
 body=cream if variant=='cups' else dark
 for o in objects:o.data.materials.clear();o.data.materials.append(body)
 lo,hi=bounds(objects);x=(hi.x-lo.x)*.42;bottom=lo.z+.04;top=hi.z-.04;y=lo.y-.012
 for side in [1,-1]:
  # Compose face in a canonical front plane, then mirror copies onto the back.
  face=[]
  line(face,'Authored frame',[(-x,y,bottom),(x,y,bottom),(x,y,top),(-x,y,top),(-x,y,bottom)],.007,gold)
  text(face,'XIV',(0,y-.01,hi.z-.13),.13,ink if variant=='cups' else cream)
  if variant=='cups':
   for cx,z in [(-.105,.32),(.105,.50)]:
    line(face,'Cup rim',[(cx-.065,y-.008,z+.06),(cx+.065,y-.008,z+.06)],.012,gold)
    line(face,'Cup sides',[(cx-.055,y-.008,z+.06),(cx-.04,y-.008,z-.02),(cx+.04,y-.008,z-.02),(cx+.055,y-.008,z+.06)],.011,gold)
    line(face,'Cup foot',[(cx,y-.008,z-.02),(cx,y-.008,z-.08),(cx-.045,y-.008,z-.08),(cx+.045,y-.008,z-.08)],.009,gold)
   line(face,'Pouring red fluid',[(.06,y-.012,.55),(.01,y-.012,.48),(-.015,y-.012,.41),(-.06,y-.012,.37)],.012,red)
  text(face,'TEMPERANCE',(0,y-.015,lo.z+.115),.048,ink if variant=='cups' else cream)
  if side==-1:
   for o in face:
    o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4);o.data.transform(Matrix.Diagonal((-1,-1,1,1)))
  objects.extend(face)
 export('temperance-'+variant,objects,'card-02',adaptations=['Uniform fit; upright orientation','Explicit replacement paper palette','Authored XIV, frame and two-cup face on both sides','Game font converted to editable mesh'],meaning='existing single-use Temperance card')
(OUT/'manifest.json').write_text(json.dumps(dict(recipe='scripts/export_medicine_models.py',selection=['1A','2A','keep existing poop'],models=records),indent=2)+'\n')
