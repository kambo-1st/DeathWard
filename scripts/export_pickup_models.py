"""Batch09 selected pickup meshes. Run with Blender; source packs remain untouched.
Hearts are explicitly authored; token/TNT bodies retain owned pack geometry.
"""
from pathlib import Path
import bpy, bmesh, hashlib, json, math
from mathutils import Matrix, Vector
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'assets/props/pickup-models';OUT.mkdir(parents=True,exist_ok=True)
originals=[]
records=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def begin(name=None):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 if name is None:return []
 pack,prefab={'coin_token':('town','Prefabs/Props/SM_Prop_Poker_Chip_01.prefab'),'tnt_box':('frontier','Prefabs/Props/SM_Prop_Tnt_Box.prefab')}[name]
 source=ROOT/'assets'/pack/'town.glb';manifest=source.with_name('town.manifest.json')
 placements=json.loads(manifest.read_text())['placements'];parent=next(p for p in placements if p['prefab']==prefab and 'Lid' not in p['name'])
 parts=[p for p in placements if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
 matrix=lambda a:Matrix([a[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X')
 bpy.ops.import_scene.gltf(filepath=str(source));objects=[]
 for part in parts:
  o=bpy.data.objects[part['asset']];o.data=o.data.copy();o.data.transform(convert@base@matrix(part['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);objects.append(o)
 originals.append(dict(name=name,source=str(source.relative_to(ROOT)),source_sha256=sha(source),manifest_sha256=sha(manifest),prefab=prefab,parts=parts))
 return objects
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
 lo,hi=bounds(objects);record=dict(name=name,output=str(target.relative_to(ROOT)),sha256=sha(target),min_z_up=list(lo),max_z_up=list(hi),**extra)
 if source:
  original=next(v for v in originals if v['name']==source)
  record.update(source=original['source'],source_sha256=original['source_sha256'],manifest_sha256=original['manifest_sha256'],prefab=original['prefab'],parts=original['parts'])
 records.append(record)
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
 export('heart-faceted-half' if half else 'heart-faceted',objects,kind='authored low-poly full/half heart mesh; no pack source',reference='Selected authored replacement of the sphere/cube placeholder')
# Three actual currency values, keeping the existing nickel/dime colours.
for value,palette in [(1,((.85,.56,.12),(.48,.27,.055),(.98,.79,.35))),
                       (5,((.74,.77,.80),(.38,.40,.43),(.94,.94,.90))),
                       (10,((.84,.90,.94),(.45,.51,.57),(.98,.98,.95)))]:
 objects=begin('coin_token');fit(objects,.12,.8)
 gold,edge,light=[mat(n,c) for n,c in zip(['Coin face','Coin edge','Raised value'],palette)]
 for o in objects:
  o.data.materials.clear();o.data.materials.append(gold);o.data.materials.append(edge)
  for face in o.data.polygons:face.material_index=0 if abs(face.normal.z)>.7 else 1
 lo,hi=bounds(objects)
 glyphs={'1':['010','110','010','010','111'],'5':['111','100','111','001','111'],'0':['111','101','101','101','111']}
 for side in [-1,1]:
  z=(hi.z if side>0 else lo.z)+side*.008
  digits=str(value);pixel=.065 if len(digits)==1 else .052
  for digit,char in enumerate(digits):
   for row,linebits in enumerate(glyphs[char]):
    for col,bit in enumerate(linebits):
     if bit=='1':cube(objects,'Value '+digits,((digit*4+col-(len(digits)*4-2)/2)*pixel*side,(2-row)*pixel,z),(pixel*.98,pixel*.98,.012),light)
 export('coin-'+str(value),objects,'coin_token',kind='owned token geometry with explicit palette and raised value',adaptations=['Uniform fit','Gold penny / silver nickel / pale dime','Raised '+str(value)+' on both faces'])

def signature(mesh,indices):
 rows=[]
 for i in indices:
  f=mesh.polygons[i];corners=[]
  for li in f.loop_indices:
   v=mesh.vertices[mesh.loops[li].vertex_index].co;uv=mesh.uv_layers.active.data[li].uv
   corners.append(tuple(round(float(x),7) for x in (*v,*uv)))
  rows.append((f.material_index,min(tuple(corners[n:]+corners[:n]) for n in range(len(corners)))))
 return hashlib.sha256(repr(sorted(rows)).encode()).hexdigest()
# Identify the same complete connected TNT component reviewed in candidate A.
objects=begin('tnt_box');assert len(objects)==1;o=objects[0]
parent=list(range(len(o.data.vertices)));at={}
def find(v):
 while parent[v]!=v:parent[v]=parent[parent[v]];v=parent[v]
 return v
def join(a,b):parent[find(a)]=find(b)
for i,v in enumerate(o.data.vertices):
 key=tuple(round(x,5) for x in v.co)
 if key in at:join(i,at[key])
 else:at[key]=i
for f in o.data.polygons:
 for v in f.vertices:join(f.vertices[0],v)
groups={}
for f in o.data.polygons:groups.setdefault(find(f.vertices[0]),[]).append(f.index)
groups=sorted(groups.values(),key=lambda ids:(-len(ids),ids[0]))
keep=set(groups[3]);assert len(keep)==72
expected=signature(o.data,keep)
bm=bmesh.new();bm.from_mesh(o.data);bm.faces.ensure_lookup_table()
bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.index not in keep],context='FACES')
bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS');bm.to_mesh(o.data);bm.free();o.data.update()
actual=signature(o.data,range(len(o.data.polygons)));assert actual==expected
o.data.transform(Matrix.Rotation(-math.pi/2,4,'Z')@o.matrix_world);o.matrix_world=Matrix.Identity(4)
objects=[o];fit(objects,.25,1.0)
fuse=mat('Dynamite fuse',(.45,.31,.10));lo,hi=bounds(objects)
line(objects,'Visible fuse',[(hi.x-.01,0,0),(.57,0,.04),(.63,0,.12)],.02,fuse)
export('dynamite-stick',objects,'tnt_box',kind='intact source TNT component with authored fuse',component=3,preserved_faces=len(keep),geometry_uv_material_sha256=actual,preservation_verified=True,adaptations=['Uniform fit and orientation','Authored fuse ending at existing runtime spark'],charge_units=1)
(OUT/'manifest.json').write_text(json.dumps(dict(recipe='scripts/export_pickup_models.py',selection=['1A','2A','3A'],models=records),indent=2)+'\n')
