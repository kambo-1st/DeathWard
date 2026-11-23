"""Batch09 candidate adaptations only; no production mappings/assets changed.

The heart-shaped option is intentionally authored geometry, retaining the
familiar full/half silhouettes. Other bodies use owned pack meshes; badges/fuses/bindings and
the coin palette are explicit adaptations, not claimed original prefab parts.
"""
from pathlib import Path
import bpy, bmesh, hashlib, json, math, runpy
from mathutils import Matrix, Vector
ROOT=Path(__file__).resolve().parents[4];REPORT=Path(__file__).resolve().parent
OUT=Path('/tmp/deathward-model-batch-09');OUT.mkdir(exist_ok=True)
runpy.run_path(str(REPORT/'inspect-export.py'))
runpy.run_path(str(REPORT/'inspect-parts.py'))
originals=json.loads((REPORT/'inspection-provenance.json').read_text())
parts=json.loads((REPORT/'parts-inventory.json').read_text())
records=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def begin(name=None):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 if name:bpy.ops.import_scene.gltf(filepath='/tmp/deathward-model-batch-09-research/'+name+'.glb')
 return [o for o in bpy.data.objects if o.type=='MESH']
def bounds(objects):
 ps=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 return Vector([min(v[i] for v in ps) for i in range(3)]),Vector([max(v[i] for v in ps) for i in range(3)])
def fit(objects,height,span):
 lo,hi=bounds(objects);scale=min(height/(hi.z-lo.z),span/max(hi.x-lo.x,hi.y-lo.y))
 for o in objects:o.data.transform(Matrix.Scale(scale,4)@Matrix.Translation(-(lo+hi)/2)@o.matrix_world);o.matrix_world=Matrix.Identity(4)
 return bounds(objects)
def mat(name,color):
 m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
 node=m.node_tree.nodes['Principled BSDF'];node.inputs['Base Color'].default_value=(*color,1);node.inputs['Roughness'].default_value=.65
 return m
def cube(objects,name,p,size,material):
 bpy.ops.mesh.primitive_cube_add(size=1,location=p);o=bpy.context.object;o.name=name;o.scale=size
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(material);objects.append(o);return o
def sphere(objects,p,r,material):
 bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=r,location=p);o=bpy.context.object
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(material);objects.append(o)
def line(objects,name,points,radius,material):
 curve=bpy.data.curves.new(name,'CURVE');curve.dimensions='3D';curve.bevel_depth=radius;curve.bevel_resolution=0;curve.resolution_u=1
 spline=curve.splines.new('POLY');spline.points.add(len(points)-1)
 for v,p in zip(spline.points,points):v.co=(*p,1)
 o=bpy.data.objects.new(name,curve);bpy.context.collection.objects.link(o);bpy.context.view_layer.objects.active=o;o.select_set(True)
 bpy.ops.object.convert(target='MESH');o=bpy.context.object;o.data.materials.append(material);objects.append(o)
def export(name,objects,source=None,**extra):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 target=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects);record=dict(name=name,output=str(target),sha256=sha(target),min_z_up=list(lo),max_z_up=list(hi),**extra)
 if source:
  original=next(v for v in originals if v['name']==source)
  record.update(source=original['source'],source_sha256=original['source_sha256'],prefab=original['prefab'],parts=original['parts'])
 records.append(record)
def heart_badge(objects,half=False):
 # A top-facing patch on the pouch; both full and half are visibly previewed.
 lo,hi=bounds(objects);cream=mat('Authored health patch',(.94,.85,.65));red=mat('Authored red heart',(.79,.11,.075))
 z=hi.z+.012
 cube(objects,'Health patch',(0,0,z),(.32,.32,.012),cream)
 points=[(0,.06),(.05,.115),(.11,.115),(.16,.06),(.14,-.02),(0,-.16),(-.14,-.02),(-.16,.06),(-.11,.115),(-.05,.115)]
 if half:points=[(0,.06),(0,-.16),(-.14,-.02),(-.16,.06),(-.11,.115),(-.05,.115)]
 n=len(points);vs=[(x,y,z+.01+layer*.008) for layer in [0,1] for x,y in points]
 faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
 mesh=bpy.data.meshes.new('Health heart');mesh.from_pydata(vs,[],faces);mesh.update();mesh.materials.append(red)
 o=bpy.data.objects.new('Health heart',mesh);bpy.context.collection.objects.link(o);objects.append(o)

# An explicit authored-heart choice, not a fictional heart asset from a pack.
for half in [False,True]:
 objects=begin();red=mat('Current pickup red',(203/255,86/255,63/255))
 outline=[(0,.12),(.15,.27),(.32,.27),(.44,.13),(.4,-.08),(0,-.46),(-.4,-.08),(-.44,.13),(-.32,.27),(-.15,.27)]
 if half:outline=[(0,.12),(0,-.46),(-.4,-.08),(-.44,.13),(-.32,.27),(-.15,.27)]
 cx=-.18 if half else 0;cz=-.065;n=len(outline);vertices=[]
 for y,factor in [(-.12,.86),(-.055,1),(.055,1),(.12,.86)]:
  vertices.extend((cx+(x-cx)*factor,y,cz+(z-cz)*factor) for x,z in outline)
 vertices.extend([(cx,-.15,cz),(cx,.15,cz)])
 faces=[]
 for i in range(n):
  j=(i+1)%n;faces.extend([(4*n,j,i),(4*n+1,3*n+i,3*n+j)])
  for layer in range(3):faces.append((layer*n+i,layer*n+j,(layer+1)*n+j,(layer+1)*n+i))
 mesh=bpy.data.meshes.new('Authored faceted heart');mesh.from_pydata(vertices,[],faces);mesh.update();mesh.materials.append(red)
 o=bpy.data.objects.new('Authored faceted heart',mesh);bpy.context.collection.objects.link(o);objects.append(o)
 export('heart-faceted-half' if half else 'heart-faceted',objects,kind='authored low-poly full/half heart mesh; no pack source',reference='Retains the current heart-shaped pickup meaning; replaces the sphere/cube placeholder only if selected')
 objects=begin('medicine_pouch');fit(objects,.4,.8);heart_badge(objects,half)
 export('heart-pouch-half' if half else 'heart-pouch',objects,'medicine_pouch',kind='complete owned pouch with authored health patch',adaptations=['Uniform fit','Full or half heart patch'])

objects=begin('coin_token');fit(objects,.12,.8)
gold=mat('Adapted coin face',(.85,.56,.12));edge=mat('Adapted coin edge',(.48,.27,.055));light=mat('Coin raised mark',(.98,.79,.35))
for o in objects:
 o.data.materials.clear();o.data.materials.append(gold);o.data.materials.append(edge)
 for face in o.data.polygons:face.material_index=0 if abs(face.normal.z)>.7 else 1
lo,hi=bounds(objects)
for side in [-1,1]:
 z=(hi.z if side>0 else lo.z)+side*.008
 cube(objects,'Coin value one',(.025,0,z),(.07,.38,.012),light)
 cube(objects,'Coin numeral foot',(.025,-.17,z),(.22,.055,.012),light)
 cube(objects,'Coin numeral top',(-.025,.15,z),(.14,.065,.012),light)
export('coin-token',objects,'coin_token',kind='owned token geometry with explicit gold palette and numeral',adaptations=['Uniform fit','Two gold materials replace original chip palette','Raised value 1 on both faces'])
objects=begin('coin_nugget');fit(objects,.55,.75)
export('coin-nugget',objects,'coin_nugget',kind='complete original gold nugget',adaptations=['Uniform fit'])

def signature(mesh,indices):
 rows=[]
 for i in indices:
  f=mesh.polygons[i];corners=[]
  for li in f.loop_indices:
   v=mesh.vertices[mesh.loops[li].vertex_index].co;uv=mesh.uv_layers.active.data[li].uv
   corners.append(tuple(round(float(x),7) for x in (*v,*uv)))
  rows.append((f.material_index,min(tuple(corners[n:]+corners[:n]) for n in range(len(corners)))))
 return hashlib.sha256(repr(sorted(rows)).encode()).hexdigest()
for bundle in [False,True]:
 begin('tnt_box');entry=next(p for p in parts if p['source']=='tnt_box' and p['component']==3)
 o=bpy.data.objects[entry['object']];keep=set(entry['polygons']);expected=signature(o.data,keep)
 bm=bmesh.new();bm.from_mesh(o.data);bm.faces.ensure_lookup_table()
 bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.index not in keep],context='FACES')
 bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS');bm.to_mesh(o.data);bm.free();o.data.update()
 actual=signature(o.data,range(len(o.data.polygons)));assert actual==expected
 o.data.transform(Matrix.Rotation(-math.pi/2,4,'Z')@o.matrix_world);o.matrix_world=Matrix.Identity(4)
 objects=[o];fit(objects,.25,1.0)
 # One complete original explosive component, with an authored fuse/binding.
 if bundle:
  for dy,dz in [(-.105,0),(.105,0),(0,.18)]:
   copy=o.copy();copy.data=o.data.copy();bpy.context.collection.objects.link(copy)
   copy.data.transform(Matrix.Translation((0,dy,dz)));objects.append(copy)
  objects.remove(o);bpy.data.objects.remove(o,do_unlink=True)
 cream=mat('Dynamite binding',(.88,.79,.60));fuse=mat('Dynamite fuse',(.45,.31,.10))
 lo,hi=bounds(objects);yc=(lo.y+hi.y)/2;zc=(lo.z+hi.z)/2
 if bundle:
  for x in [-.25,.25]:line(objects,'Bundle cord',[(x,lo.y-.012,lo.z-.012),(x,hi.y+.012,lo.z-.012),(x,hi.y+.012,lo.z+.15),(x,yc,hi.z+.012),(x,lo.y-.012,lo.z+.15),(x,lo.y-.012,lo.z-.012)],.014,cream)
 line(objects,'Visible fuse',[(hi.x-.01,yc,zc),(hi.x+.10,yc,zc+.04),(hi.x+.17,yc,zc+.14)],.02,fuse)
 export('dynamite-bundle' if bundle else 'dynamite-stick',objects,'tnt_box',kind='intact source TNT component, with authored fuse/binding',component=3,preserved_faces=len(keep),geometry_uv_material_sha256=actual,preservation_verified=True,adaptations=['Uniform fit and orientation','Three component copies and two cords' if bundle else 'Single component','Authored fuse'],charge_units=1)

(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n')
