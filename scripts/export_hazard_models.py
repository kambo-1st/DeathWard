"""Export the selected batch11 A/A/A models from unchanged owned pack inputs.
Editable standalone recipe: complete rocks/panel, adapted fence tips/boards, authored cues.
"""
from pathlib import Path
import bpy,bmesh,json,hashlib,math
from mathutils import Matrix,Vector
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'assets/props/hazard-models';OUT.mkdir(parents=True,exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
SOURCES={
 'rock-01':('town','Prefabs/Environments/SM_Env_Rock_01.prefab'),
 'rock-small-01':('frontier','Prefabs/Environments/SM_Env_RockSmall_01.prefab'),
 'pike-fence-01':('frontier','Prefabs/Props/SM_Prop_PikeFence_01.prefab'),
 'quarry-planks-03':('frontier','Prefabs/Props/SM_Prop_Quarry_Planks_03.prefab'),
 'iron-panel':('frontier','Prefabs/Props/SM_Prop_Quarry_Iron_Panel_01.prefab')}
records=[];used=[];packs={}
def begin():
 global used,packs
 bpy.ops.wm.read_factory_settings(use_empty=True);used=[];packs={}
def take(name,component=None):
 pack,prefab=SOURCES[name];path=ROOT/'assets'/pack/'town.glb';manifest=path.with_name('town.manifest.json')
 if pack not in packs:
  before=set(bpy.context.scene.objects);bpy.ops.import_scene.gltf(filepath=str(path))
  packs[pack]=({o.name:o for o in bpy.context.scene.objects if o not in before and o.type=='MESH'},json.loads(manifest.read_text())['placements'])
 originals,placements=packs[pack];parent=next(p for p in placements if p['prefab']==prefab)
 parts=[p for p in placements if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
 matrix=lambda a:Matrix([a[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X');objects=[]
 for part in parts:
  # Names are scoped by pack because both GLBs use part_NNNN identifiers.
  original=next(o for key,o in originals.items() if key==part['asset'] or key.startswith(part['asset']+'.'))
  o=original.copy();o.data=original.data.copy();bpy.context.collection.objects.link(o)
  o.data.transform(convert@base@matrix(part['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);objects.append(o)
 if component is not None:
  assert len(objects)==1;o=objects[0];roots=list(range(len(o.data.vertices)));keys={}
  def find(x):
   while roots[x]!=x:roots[x]=roots[roots[x]];x=roots[x]
   return x
  def join(a,b):roots[find(a)]=find(b)
  for v in o.data.vertices:
   k=tuple(round(x,5) for x in v.co)
   if k in keys:join(v.index,keys[k])
   else:keys[k]=v.index
  for f in o.data.polygons:
   for v in f.vertices[1:]:join(f.vertices[0],v)
  groups={}
  for f in o.data.polygons:groups.setdefault(find(f.vertices[0]),[]).append(f.index)
  def extent(fs,axis):
   ps=[o.data.vertices[v].co[axis] for i in fs for v in o.data.polygons[i].vertices];return max(ps)-min(ps)
  # Whole tallest fence stake / longest board; no fragile exported-face ordering.
  keep=set(max(groups.values(),key=lambda fs:extent(fs,2 if name=='pike-fence-01' else 0)))
  bm=bmesh.new();bm.from_mesh(o.data);bm.faces.ensure_lookup_table();bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.index not in keep],context='FACES');bm.to_mesh(o.data);bm.free()
  assert len(o.data.polygons)==(48 if name=='pike-fence-01' else 52)
 used.append(dict(name=name,component=component,faces=sum(len(o.data.polygons) for o in objects),source=str(path.relative_to(ROOT)),source_sha256=sha(path),manifest_sha256=sha(manifest),prefab=prefab,parts=parts))
 return objects
def bounds(objects):
 ps=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 return Vector([min(v[i] for v in ps) for i in range(3)]),Vector([max(v[i] for v in ps) for i in range(3)])
def transform(objects,m):
 for o in objects:o.data.transform(m@o.matrix_world);o.matrix_world=Matrix.Identity(4)
def fit(objects,size,at=(0,0,0)):
 lo,hi=bounds(objects);s=Vector([size[i]/max(.0001,hi[i]-lo[i]) for i in range(3)])
 transform(objects,Matrix.Translation(Vector(at))@Matrix.Diagonal((*s,1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z))))
def material(name,rgb):
 m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True;p=m.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(*rgb,1);p.inputs['Roughness'].default_value=.85
 return m
def recolor(objects,m):
 for o in objects:
  o.data.materials.clear();o.data.materials.append(m)
  for f in o.data.polygons:f.material_index=0
  # Imported COLOR_0 can otherwise multiply the intentional state paint.
  for a in list(o.data.color_attributes):o.data.color_attributes.remove(a)
def cube(objects,name,at,size,m):
 bpy.ops.mesh.primitive_cube_add(size=1,location=at);o=bpy.context.object;o.name=name;o.scale=size;bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(m);objects.append(o)
def export(name,objects,adaptations):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 p=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(p),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects)
 records.append(dict(name=name,output=str(p.relative_to(ROOT)),sha256=sha(p),sources=list(used),adaptations=adaptations,faces=sum(len(o.data.polygons) for o in objects),min_z_up=list(lo),max_z_up=list(hi)))
def board(size,at=(0,0,0),angle=0):
 objects=take('quarry-planks-03',2)
 # Align this complete board by principal axes; preserve its faces/UV/material.
 for o in objects:
  coords=np.array([list(v.co) for v in o.data.vertices]);_,v=np.linalg.eigh(np.cov(coords.T));basis=np.array([v[:,2],v[:,1],v[:,0]])
  if np.linalg.det(basis)<0:basis[1]*=-1
  o.data.transform(Matrix(basis.tolist()).to_4x4())
 fit(objects,size);transform(objects,Matrix.Translation(Vector(at))@Matrix.Rotation(angle,4,'Z'));return objects
def tip(at,height,metal=False):
 objects=take('pike-fence-01',0);o=objects[0];lo,hi=bounds(objects);cut=hi.z-.75
 bm=bmesh.new();bm.from_mesh(o.data)
 bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00001)
 bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),dist=.00001,plane_co=(0,0,cut),plane_no=(0,0,1),clear_inner=True)
 bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary],sides=0);bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(o.data);bm.free()
 fit(objects,(.32,.32,height),at)
 if metal:recolor(objects,material('Adapted iron tip',(.57,.55,.47)))
 return objects
def crack(objects,gold=False):
 body=list(objects);bpy.context.view_layer.update();ink=material('Authored gold ore seam' if gold else 'Authored rock crack',(.83,.54,.12) if gold else (.12,.09,.07))
 paths=[]
 for side in [-1,1]:
  points=[];anchors=[(-.30,.09),(.14,.51),(-.12,.83),(.32,1.10)]
  for a,b in zip(anchors,anchors[1:]):
   for step in range(7):
    t=step/6;x=a[0]+t*(b[0]-a[0]);z=a[1]+t*(b[1]-a[1]);hits=[]
    for o in body:
     hit,at,n,_=o.ray_cast(Vector((x,side*3,z)),Vector((0,-side,0)))
     if hit:hits.append((abs(side*3-at.y),at+n*.006))
    if hits:points.append(min(hits,key=lambda h:h[0])[1])
  if len(points)>1:paths.append(points)
 # Top cue projected onto actual mesh triangles, not the old bounding box.
 points=[]
 for step in range(17):
  y=-.65+step*.08125;x=.08*math.sin(step*.7);hits=[]
  for o in body:
   hit,at,n,_=o.ray_cast(Vector((x,y,3)),Vector((0,0,-1)))
   if hit:hits.append((3-at.z,at+n*.006))
  if hits:points.append(min(hits,key=lambda h:h[0])[1])
 if len(points)>1:paths.append(points)
 for ps in paths:
  c=bpy.data.curves.new('Surface-following crack','CURVE');c.dimensions='3D';c.bevel_depth=.015;c.bevel_resolution=0;c.resolution_u=1;sp=c.splines.new('POLY');sp.points.add(len(ps)-1)
  for v,at in zip(sp.points,ps):v.co=(*at,1)
  o=bpy.data.objects.new('Authored surface cue',c);bpy.context.collection.objects.link(o);bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;bpy.ops.object.convert(target='MESH');o=bpy.context.object;o.data.materials.append(ink);objects.append(o)
for ore in [False,True]:
 begin();objects=take('rock-01');assert sum(len(o.data.polygons) for o in objects)==210;fit(objects,(2,2,1.35));crack(objects,ore)
 export('rock-ore' if ore else 'rock-angular',objects,['Complete owned Rock01 body; axis fit','Authored dark crack/gold ore cues projected onto actual mesh surfaces; retained semantic distinction'])
begin();objects=take('rock-small-01');assert sum(len(o.data.polygons) for o in objects)==74;fit(objects,(1.4,1.4,.08));export('rock-angular-broken',objects,['Complete owned small-rock group; low nonblocking debris'])
# Two assembled traps. The pointed tips are derived from a real fence component,
# trimmed at the bottom and capped; this is not an original pack spike-trap prefab.
for style in ['iron']:
 for spent in [False,True]:
  begin();objects=[]
  if style=='iron':
   panel=take('iron-panel');fit(panel,(2.08,2.08,.12),(0,0,.08));objects+=panel
  else:
   for y in [-.77,-.26,.26,.77]:objects+=board((2.08,.49,.14),(0,y,.04))
  for x in [-1.07,1.07]:objects+=board((2.3,.16,.22),(x,0,0),math.pi/2)
  for y in [-1.07,1.07]:objects+=board((1.98,.16,.22),(0,y,0))
  for x in [-.61,0,.61]:
   for y in [-.61,0,.61]:objects+=tip((x,y,.22),.06 if spent else .58,style=='iron')
  export('spikes-'+style+('-spent' if spent else ''),objects,['Assembled owned panel/board components; 2.3x2.3 footprint','Nine upper .75 portions of a complete owned pike component, trimmed and capped; fitted/repeated','Iron variant recolours the derived tips; spent preview retracts them; no contact/health changes'])
# Readable yellow pressure surfaces, shown raised and depressed. Authored paint,
# base and corner fasteners are identified separately from pack geometry.
for style in ['iron']:
 for spent in [False,True]:
  begin();objects=[];dark=material('Authored recessed base',(.19,.16,.12));gold=material('State paint',(.48,.37,.14) if spent else (.87,.64,.12));rim=material('Authored corner fasteners',(.28,.24,.16))
  cube(objects,'Authored recessed base',(0,0,.055),(1.5,1.5,.11),dark)
  z=.115 if spent else .15
  if style=='iron':
   plate=take('iron-panel');fit(plate,(1.3,1.3,.035 if spent else .09),(0,0,z));recolor(plate,gold);objects+=plate
  else:
   for y in [-.44,0,.44]:
    plank=board((1.3,.42,.035 if spent else .09),(0,y,z));objects+=plank
   # Broad yellow edge bands leave original wood visible and read as a plate.
   for x in [-.48,.48]:cube(objects,'Authored yellow edge band',(x,0,z+(.04 if spent else .095)),(.16,1.27,.015),gold)
   for y in [-.53,.53]:cube(objects,'Authored yellow edge band',(0,y,z+(.04 if spent else .095)),(.95,.16,.015),gold)
  for x in [-.53,.53]:
   for y in [-.53,.53]:cube(objects,'Authored fastener',(x,y,z+(.05 if spent else .105)),(.065,.065,.025),rim)
  export('plate-'+style+('-spent' if spent else ''),objects,['Whole corrugated panel or complete board component assembly','Authored recessed base, yellow state paint/bands and corner fasteners','Illustrative 1.5-wide raised/depressed plate; real footprint must follow secretCellSize'])
(OUT/'manifest.json').write_text(json.dumps(dict(recipe='scripts/export_hazard_models.py',selection=['1A','2A','3A'],models=records),indent=2)+'\n')
print('PASS seven selected runtime meshes exported')
