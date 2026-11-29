"""Preview-only owned asset adaptations. Existing web A is drawn by render.cpp.
Run inspect-export.py first. No production/source/preset changes.
"""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix,Vector
ROOT=Path(__file__).resolve().parents[4];REPORT=Path(__file__).resolve().parent
IN=Path('/tmp/deathward-model-batch-12-research');OUT=Path('/tmp/deathward-model-batch-12');OUT.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
sources={r['name']:r for r in json.loads((REPORT/'inspection-provenance.json').read_text())};records=[];used=[]
def begin():
 global used
 bpy.ops.wm.read_factory_settings(use_empty=True);used=[]
def take(name):
 p=IN/(name+'.glb');assert sha(p)==sources[name]['sha256'];before=set(bpy.context.scene.objects);bpy.ops.import_scene.gltf(filepath=str(p));objects=[o for o in bpy.context.scene.objects if o not in before and o.type=='MESH']
 for o in objects:o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
 used.append(sources[name]);return objects
def bounds(objects):
 ps=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 return Vector([min(v[i] for v in ps) for i in range(3)]),Vector([max(v[i] for v in ps) for i in range(3)])
def transform(objects,m):
 for o in objects:o.data.transform(m@o.matrix_world);o.matrix_world=Matrix.Identity(4)
def fit(objects,size,at=(0,0,0)):
 lo,hi=bounds(objects);scale=Vector([size[i]/max(.00001,hi[i]-lo[i]) for i in range(3)])
 transform(objects,Matrix.Translation(Vector(at))@Matrix.Diagonal((*scale,1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))))
def mat(name,c):
 m=bpy.data.materials.new(name);m.diffuse_color=(*c,1);m.use_nodes=True;n=m.node_tree.nodes['Principled BSDF'];n.inputs['Base Color'].default_value=(*c,1);n.inputs['Roughness'].default_value=.8;return m
def recolor(objects,m):
 for o in objects:
  o.data.materials.clear();o.data.materials.append(m)
  for f in o.data.polygons:f.material_index=0
  for a in list(o.data.color_attributes):o.data.color_attributes.remove(a)
def line(objects,name,points,radius,m):
 c=bpy.data.curves.new(name,'CURVE');c.dimensions='3D';c.bevel_depth=radius;c.bevel_resolution=0;c.resolution_u=1;sp=c.splines.new('POLY');sp.points.add(len(points)-1)
 for v,p in zip(sp.points,points):v.co=(*p,1)
 o=bpy.data.objects.new(name,c);bpy.context.collection.objects.link(o);bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;bpy.ops.object.convert(target='MESH');o=bpy.context.object;o.data.materials.append(m);objects.append(o)
def sphere(objects,name,at,radius,m):
 bpy.ops.mesh.primitive_uv_sphere_add(segments=8,ring_count=4,radius=radius,location=at);o=bpy.context.object;o.name=name;o.data.materials.append(m);objects.append(o)
def export(name,objects,adaptations,**extra):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 p=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(p),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects);records.append(dict(name=name,output=str(p),sha256=sha(p),sources=list(used),adaptations=adaptations,faces=sum(len(o.data.polygons) for o in objects),min_z_up=list(lo),max_z_up=list(hi),**extra))
# B is explicitly a rope-snare interpretation of the same slowing tile.
begin();objects=take('rope-01');second=take('rope-01');transform(second,Matrix.Translation((.27,.08,0))@Matrix.Rotation(math.pi*.67,4,'Z'));objects+=second;fit(objects,(1.6,1.6,.065));export('web-rope',objects,['Two complete296-face owned rope coils, overlapped and flattened','Rope-snare substitution, not a discovered spiderweb model','Nonblocking slowing tile; disappears on destruction like the current web'])
# Fitted complete bodies inside the actual retained octagonal pedestal planes.
for name,source in [('pedestal-stump','stump-01'),('pedestal-stone','rock-flat')]:
 begin();objects=take(source);lo,hi=bounds(objects);transform(objects,Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))))
 normals=[(math.cos(math.pi/8+k*math.pi/4),math.sin(math.pi/8+k*math.pi/4)) for k in range(8)]
 extent=max(v.co.x*x+v.co.y*y for o in objects for v in o.data.vertices for x,y in normals);lo,hi=bounds(objects)
 k=.98*math.cos(math.pi/8)/extent;transform(objects,Matrix.Diagonal((k,k,.7/(hi.z-lo.z),1)))
 assert all(v.co.x*x+v.co.y*y<=math.cos(math.pi/8)+.00001 for o in objects for v in o.data.vertices for x,y in normals)
 export(name,objects,['Complete owned body; horizontal fit within unchanged radius1 octagonal footprint','Height fitted to existing.7 pedestal geometry; item sample is renderer-only'],pedestal_planes_checked=True)
# A uses three complete TNT components from the accepted derived asset. Its
# existing authored fuse is omitted; a single assembly fuse/bindings are explicit.
accepted=ROOT/'assets/props/pickup-models/dynamite-stick.glb';accepted_manifest=json.loads((accepted.parent/'manifest.json').read_text());original=next(m for m in accepted_manifest['models'] if m['name']=='dynamite-stick')
assert sha(accepted)==original['sha256']
variants={'ordinary':(.19,.17,.20),'super':(.62,.19,.12),'hot':(.72,.29,.13),'sad':(.31,.45,.56),'brimstone':(.28,.15,.18)}
for style in ['bundle','keg']:
 for variant,color in variants.items():
  begin();objects=[];paint=mat('Existing payload identity '+variant,color);binding=mat('Authored bindings',(.88,.79,.62));ink=mat('Authored dark cue',(.08,.065,.06));red=mat('Authored Brimstone cross',(.69,.16,.12));fuse=mat('Authored fuse',(.74,.66,.49))
  if style=='bundle':
   for y,z in [(-.105,0),(.105,0),(0,.18)]:
    before=set(bpy.context.scene.objects);bpy.ops.import_scene.gltf(filepath=str(accepted));added=[o for o in bpy.context.scene.objects if o not in before and o.type=='MESH'];body=[o for o in added if len(o.data.polygons)==72];assert len(body)==1
    o=body[0];o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
    fit(body,(.70,.19,.19),(0,y,z));recolor(body,paint);objects+=body
    used.append(dict(source=str(accepted.relative_to(ROOT)),sha256=sha(accepted),component_faces=72,original_pack_source=original['source'],original_source_sha256=original['source_sha256'],original_prefab=original['prefab'],geometry_uv_material_sha256=original['geometry_uv_material_sha256']))
   for x in [-.15,.15]:line(objects,'Authored binding',[(x,-.22,.02),(x,-.22,.15),(x,-.11,.38),(x,.11,.38),(x,.22,.15),(x,.22,.02),(x,-.22,.02)],.018,binding)
   anchor=(.34,0,.29);tip=(.47,0,.52)
  else:
   body=take('tnt-barrel');fit(body,(.56,.56,.57));recolor(body,paint)
   # Keep the owned hoop geometry readable with dark bands; no extra crate/body.
   for o in body:
    o.data.materials.append(ink)
    for f in o.data.polygons:
     z=sum(o.data.vertices[v].co.z for v in f.vertices)/len(f.vertices)
     if .08<z<.16 or .40<z<.48:f.material_index=1
   objects+=body;anchor=(.07,0,.57);tip=(.18,0,.77)
  if variant=='brimstone':
   fit(objects,(.68,.60,.20));anchor=(.18,0,.20);tip=(.28,0,.40)
   for d in [(1,0),(0,1)]:line(objects,'Existing crossed directional cue',[(-d[0]*.25,-d[1]*.25,.215),(d[0]*.25,d[1]*.25,.215)],.02,red)
  line(objects,'Authored visible fuse',[anchor,((anchor[0]+tip[0])/2,0,tip[2]-.04),tip],.018,fuse)
  if variant=='hot':
   # Static preview of the retained flame cue; actual flame/fuse motion remains runtime work.
   base=(0,0,.44 if style=='bundle' else .59);bpy.ops.mesh.primitive_cone_add(vertices=6,radius1=.09,radius2=0,depth=.23,location=(base[0],base[1],base[2]+.115));o=bpy.context.object;o.name='Preview of existing hot cue';o.data.materials.append(mat('Hot cue gold',(1,.68,.13)));objects.append(o)
  if variant=='sad':
   y=-.20 if style=='bundle' else -.28;z=.20 if style=='bundle' else .32
   for x in [-.075,.075]:sphere(objects,'Existing paired sad marks',(x,y-.005,z),.035,ink)
  export('bomb-'+style+('' if variant=='ordinary' else '-'+variant),objects,['Owned TNT component assembly' if style=='bundle' else 'Complete owned TNT barrel; dark hoop paint','Explicit payload palettes, bindings/fuse and existing-type identity cues','Brimstone variant keeps low crossed silhouette; hot cue here is static preview only'],variant=variant,fuse_tip=tip)
(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n');print('PASS13 candidate meshes exported; web A retained as current renderer geometry')
