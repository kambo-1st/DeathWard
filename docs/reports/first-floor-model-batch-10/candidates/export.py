"""Batch10 candidate adaptations only. Never changes production mappings.

Bottles/card/mound retain owned geometry; colour bands, glyphs and custom
coiled poop are explicit authored additions. Run inspect-export.py first.
"""
from pathlib import Path
import bpy,hashlib,json,math
from mathutils import Matrix,Vector
ROOT=Path(__file__).resolve().parents[4];REPORT=Path(__file__).resolve().parent
OUT=Path('/tmp/deathward-model-batch-10');OUT.mkdir(exist_ok=True)
source_records=json.loads((REPORT/'inspection-provenance.json').read_text());records=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def begin(source=None):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 if source:bpy.ops.import_scene.gltf(filepath='/tmp/deathward-model-batch-10-research/'+source+'.glb')
 objects=[o for o in bpy.data.objects if o.type=='MESH']
 for o in objects:o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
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
 lo,hi=bounds(objects);d=dict(name=name,output=str(p),sha256=sha(p),min_z_up=list(lo),max_z_up=list(hi),**extra)
 if source:
  original=next(v for v in source_records if v['name']==source)
  d.update(source=original['source'],source_sha256=original['source_sha256'],prefab=original['prefab'],parts=original['parts'])
 records.append(d)
# Medicine bottles: same held-pill behaviour, no heart/effect symbol or healing promise.
for name,source in [('medicine-flask','bottle-06'),('medicine-vial','bottle-07')]:
 objects=begin(source);lo,hi=fit(objects,.72,.48)
 # The original source body is untouched; raised two-colour labels are authored.
 blue=material('Pill colour first half',(68/255,116/255,182/255));cream=material('Pill colour second half',(228/255,226/255,211/255));border=material('Label edge',(.22,.18,.12))
 width=(hi.x-lo.x)*.70;height=.24;z=hi.z*.36;y=lo.y-.006
 cube(objects,'Two colour label edge',(0,y,z),(width+.025,.012,height+.025),border)
 for i,m in enumerate([blue,cream]):cube(objects,'Unidentified pill colour band '+str(i),((i-.5)*width/2,y-.009,z),(width/2,.008,height),m)
 # Repeat on the back so the pill identity does not disappear behind the bottle.
 for i,m in enumerate([blue,cream]):cube(objects,'Back colour band '+str(i),((i-.5)*width/2,hi.y+.012,z),(width/2,.008,height),m)
 export(name,objects,source,adaptations=['Uniform size','Authored two-colour identification bands; sample is existing blue/white colour2'],meaning='held pill; effect unknown until used; does not grant a health upgrade')
# Both surfaces use the complete owned Card02 body, with explicitly authored face art.
for variant in ['cups','drop']:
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
  else:
   # Faceted raised drop: unmistakable blood-machine cue, no new effect.
   outline=[(0,.56),(.11,.39),(.105,.32),(.065,.275),(0,.26),(-.065,.275),(-.105,.32),(-.11,.39)]
   vertices=[(xx,y-.018,zz) for xx,zz in outline]+[(0,y-.040,.37)]
   mesh=bpy.data.meshes.new('Blood drop');mesh.from_pydata(vertices,[],[(8,i,(i+1)%8) for i in range(8)]);mesh.materials.append(red)
   o=bpy.data.objects.new('Authored blood drop',mesh);bpy.context.collection.objects.link(o);face.append(o)
  text(face,'TEMPERANCE',(0,y-.015,lo.z+.115),.048,ink if variant=='cups' else cream)
  if side==-1:
   for o in face:
    o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4);o.data.transform(Matrix.Diagonal((-1,-1,1,1)))
  objects.extend(face)
 export('temperance-'+variant,objects,'card-02',adaptations=['Uniform fit; upright orientation','Explicit replacement paper palette','Authored XIV, frame and two-cup/blood-drop face on both sides','Game font converted to editable mesh'],meaning='existing single-use Temperance card')
# Owned ground-mound option. A natural manure clump, not claimed a literal pack poop asset.
objects=begin('pile-01');brown=material('Manure brown',(88/255,65/255,39/255));dry=material('Dry facets',(122/255,91/255,53/255))
for o in objects:
 o.data.materials.clear();o.data.materials.append(brown);o.data.materials.append(dry)
 for f in o.data.polygons:f.material_index=int(f.normal.z>.75)
# Stack three overlapping complete source mounds to avoid stretching one flat
# dust patch into a tall rock. Original faces are copied, not carved away.
source=objects[0];stack=[]
for span,z,x,y in [(1.30,0,0,0),(.95,.22,-.07,.02),(.60,.40,.03,-.02)]:
 o=source.copy();o.data=source.data.copy();bpy.context.collection.objects.link(o);fit([o],2,span);o.data.transform(Matrix.Translation((x,y,z)));stack.append(o)
objects=stack
lo,hi=bounds(objects);scales=Vector((1.28938/(hi.x-lo.x),1.28938/(hi.y-lo.y),1.155/(hi.z-lo.z)))
for o in objects:o.data.transform(Matrix.Diagonal((*scales,1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))))
export('manure-mound',objects,'pile-01',adaptations=['Three overlapping complete owned mound copies','Explicit brown material adaptation','Fit to accepted source414 sample1.28938 footprint/1.155 height; physics unchanged'],meaning='visual proposal for existing shootable dung')
# Five very low copies of the same original geometry, retaining open floor between crumbs.
original=objects[0];fragments=[]
for i,(x,y,size) in enumerate([(-.24,-.15,.055),(.17,-.09,.08),(-.1,.2,.04),(.3,.18,.06),(.01,.01,.045)]):
 o=original.copy();o.data=original.data.copy();bpy.context.collection.objects.link(o);lo,hi=bounds([o]);radius=min(.18,1.28938*.70/1.3125*size)
 o.data.transform(Matrix.Diagonal((radius*2/(hi.x-lo.x),radius*1.5/(hi.y-lo.y),radius*.8/(hi.z-lo.z),1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))))
 o.data.transform(Matrix.Translation((x*1.28938*.70/1.3125,y*1.28938*.70/1.3125,.012)));fragments.append(o)
export('manure-mound-broken',fragments,'pile-01',adaptations=['Five separated low original-mesh crumbs; accepted remnant scale'],meaning='nonblocking destroyed dung presentation')
# Explicit custom alternative: low-poly coiled silhouette; never attributed to a pack.
objects=begin();brown=material('Coiled brown',(88/255,65/255,39/255));dry=material('Dry facets',(122/255,91/255,53/255))
vertices=[];faces=[];rings=64;sides=7
for i in range(rings):
 t=i/(rings-1);angle=t*math.pi*5.2;radius=.44*(1-t)**.75;tube=.20*(1-.52*t)*(1 if t<.94 else max(.025,(1-t)/.06))
 center=Vector((math.cos(angle)*radius,math.sin(angle)*radius,.19+t*.83))
 radial=Vector((math.cos(angle),math.sin(angle),0))
 for j in range(sides):
  a=j*2*math.pi/sides;vertices.append(center+radial*math.cos(a)*tube+Vector((0,0,math.sin(a)*tube)))
for i in range(rings-1):
 for j in range(sides):k=i*sides+j;n=i*sides+(j+1)%sides;faces.append((k,k+sides,n+sides,n))
faces += [tuple(range(sides)),tuple((rings-1)*sides+j for j in reversed(range(sides)))]
mesh=bpy.data.meshes.new('Authored low-poly coil');mesh.from_pydata(vertices,[],faces);mesh.update();mesh.materials.append(brown);mesh.materials.append(dry)
for f in mesh.polygons:f.material_index=int(f.normal.z>.65)
o=bpy.data.objects.new('Authored coiled poop',mesh);bpy.context.collection.objects.link(o);objects.append(o)
# Broad, grounded base joins the first turn; no unsupported floating coil.
bpy.ops.mesh.primitive_uv_sphere_add(segments=14,ring_count=6,radius=1,location=(0,0,.12));base=bpy.context.object;base.name='Authored grounded base';base.scale=(.57,.57,.17);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
for v in base.data.vertices:v.co.z=max(0,v.co.z)
base.data.materials.append(brown);objects.append(base)
lo,hi=bounds(objects)
normalize=Matrix.Diagonal((1.28938/(hi.x-lo.x),1.28938/(hi.y-lo.y),1.155/(hi.z-lo.z),1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z)))
for o in objects:o.data.transform(normalize)
export('poop-coil',objects,kind='explicit authored mesh; no pack poop source',meaning='same accepted wide dung bounds and behaviour')
fragments=[]
for x,y,size in [(-.24,-.15,.055),(.17,-.09,.08),(-.1,.2,.04),(.3,.18,.06),(.01,.01,.045)]:
 radius=min(.18,1.28938*.70/1.3125*size);bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1,location=(x*1.28938*.70/1.3125,y*1.28938*.70/1.3125,.012+radius*.4));o=bpy.context.object;o.scale=(radius,radius*.75,radius*.4);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(brown);fragments.append(o)
export('poop-coil-broken',fragments,kind='explicit authored separated crumbs',meaning='nonblocking destroyed dung presentation')
(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n')
