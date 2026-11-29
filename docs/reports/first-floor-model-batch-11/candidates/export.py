"""Editable preview-only pack adaptations. Run inspect-export.py and inspect-components.py first.
No production mapping, gameplay or source pack is modified.
"""
from pathlib import Path
import bpy,bmesh,json,hashlib,math
from mathutils import Matrix,Vector
import numpy as np
ROOT=Path(__file__).resolve().parents[4];REPORT=Path(__file__).resolve().parent
IN=Path('/tmp/deathward-model-batch-11-research');OUT=Path('/tmp/deathward-model-batch-11');OUT.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
source={r['name']:r for r in json.loads((REPORT/'inspection-provenance.json').read_text())}
components=json.loads((REPORT/'component-inspection.json').read_text());records=[];used=[]
def begin():
 global used
 bpy.ops.wm.read_factory_settings(use_empty=True);used=[]
def take(name,component=None):
 p=IN/(name+'.glb');assert sha(p)==source[name]['sha256']
 before=set(bpy.context.scene.objects);bpy.ops.import_scene.gltf(filepath=str(p));objects=[o for o in bpy.context.scene.objects if o not in before and o.type=='MESH']
 for o in objects:
  o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
 if component is not None:
  info=next(r for r in components if r['name']==name and r['component']==component);assert len(objects)==1
  o=objects[0];bm=bmesh.new();bm.from_mesh(o.data);bm.faces.ensure_lookup_table();keep=set(info['faces']);bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.index not in keep],context='FACES')
  bm.to_mesh(o.data);bm.free();assert len(o.data.polygons)==len(keep)
 used.append(dict(name=name,component=component,faces=sum(len(o.data.polygons) for o in objects),source=source[name]))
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
 records.append(dict(name=name,output=str(p),sha256=sha(p),sources=list(used),adaptations=adaptations,faces=sum(len(o.data.polygons) for o in objects),min_z_up=list(lo),max_z_up=list(hi)))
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
# Whole rock prefabs, fitted to one illustrative existing 2x2x1.35 box.
for name,body,crumbs in [('rock-angular','rock-01','rock-small-01'),('rock-cluster','quarry-rocks','rock-small-02')]:
 begin();objects=take(body);fit(objects,(2,2,1.35));export(name,objects,['Complete owned prefab; documented axis fitting to illustrative 2x2x1.35 collision box','Existing crack/gold ore cues would remain in integration'])
 begin();objects=take(crumbs);fit(objects,(1.4,1.4,.08));export(name+'-spent',objects,['Whole owned small-rock group; low nonblocking preview debris; final actor bounds remain authoritative'])
# Two assembled traps. The pointed tips are derived from a real fence component,
# trimmed at the bottom and capped; this is not an original pack spike-trap prefab.
for style in ['iron','timber']:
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
for style in ['iron','timber']:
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
(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n')
print('PASS 12 preview meshes exported; production mapping unchanged')
